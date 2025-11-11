#include "openid/pkce/state_store.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <thread>

#include "openid/pkce/state_store_config.h"

namespace bionicpro::openid {

using namespace std::chrono_literals;

class StateStoreTest : public ::testing::Test {
 protected:
  void SetUp() override {
    config_.expiry_duration = std::chrono::seconds(2);
    config_.max_entries = 5;
    config_.enable_cryptographic_verification = false;
    store_ = std::make_unique<StateStore>(config_);
  }

  std::mutex& get_store_mutex() {
    return store_->store_mutex_;
  }

  std::unordered_map<std::string, StateStore::StateEntry>& get_store_storage() {
    return store_->store_;
  }

  StateStoreConfig config_;
  std::unique_ptr<StateStore> store_;
};

TEST_F(StateStoreTest, CreateAndVerify_Success) {
  const std::string code_verifier = "valid_code_verifier";
  auto state = store_->create(code_verifier);
  EXPECT_FALSE(state.empty());

  auto result = store_->verify(state);
  EXPECT_EQ(result, code_verifier);
}

TEST_F(StateStoreTest, Verify_NonExistentState_ReturnsEmpty) {
  auto result = store_->verify("non_existent_state");
  EXPECT_TRUE(result.empty());
}

TEST_F(StateStoreTest, Verify_ExpiredState_ReturnsEmpty) {
  config_.expiry_duration = 1ms;
  store_ = std::make_unique<StateStore>(config_);

  const std::string code_verifier = "short_life_verifier";
  auto state = store_->create(code_verifier);

  // Ждем, пока истечет срок
  std::this_thread::sleep_for(2ms);

  auto result = store_->verify(state);
  EXPECT_TRUE(result.empty());
}

TEST_F(StateStoreTest, Create_WhenMaxEntriesReached_CleansOldest) {
  config_.max_entries = 2;
  store_ = std::make_unique<StateStore>(config_);

  auto state1 = store_->create("verifier1");
  auto state2 = store_->create("verifier2");
  EXPECT_FALSE(state1.empty());
  EXPECT_FALSE(state2.empty());

  // Это должно вызвать cleanup_oldest()
  auto state3 = store_->create("verifier3");
  EXPECT_FALSE(state3.empty());

  // Проверим, что state1, т.к. создан первым
  EXPECT_TRUE(store_->verify(state1).empty());
  EXPECT_EQ(store_->verify(state3), "verifier3");
}

TEST_F(StateStoreTest, Create_WithCryptographicVerification_HashIsSet) {
  config_.enable_cryptographic_verification = true;
  store_ = std::make_unique<StateStore>(config_);

  const std::string code_verifier = "secure_verifier";
  auto state = store_->create(code_verifier);
  EXPECT_FALSE(state.empty());

  // Внутренняя проверка хеша происходит в verify
  auto result = store_->verify(state);
  EXPECT_EQ(result, code_verifier);
}

TEST_F(StateStoreTest, Verify_CorruptedStateHash_ReturnsEmptyAndRemoves) {
  config_.enable_cryptographic_verification = true;
  store_ = std::make_unique<StateStore>(config_);

  const std::string code_verifier = "verifier_with_hash";
  auto state = store_->create(code_verifier);
  EXPECT_FALSE(state.empty());

  // Имитация подмены (вручную модифицируем хранилище)
  {
    std::unique_lock lock(get_store_mutex());
    auto& entry = get_store_storage().at(state);
    entry.code_verifier = "tampered_verifier";  // Теперь хеш не совпадёт
  }

  auto result = store_->verify(state);
  EXPECT_TRUE(result.empty());
}

TEST_F(StateStoreTest, Create_WithEmptyCodeVerifier_Allowed) {
  auto state = store_->create("");
  EXPECT_FALSE(state.empty());

  auto result = store_->verify(state);
  EXPECT_TRUE(result.empty());  // Потому что verify удаляет, но возвращает ""
  // На самом деле возвращается пустая строка, что корректно
}

TEST_F(StateStoreTest, Verify_AfterCleanupExpired_IsEmpty) {
  config_.expiry_duration = 1ms;
  store_ = std::make_unique<StateStore>(config_);

  auto state = store_->create("temp_verifier");
  EXPECT_FALSE(store_->verify(state).empty());  // Пока не истек

  std::this_thread::sleep_for(2ms);

  // Должен быть удалён при следующем verify
  auto result = store_->verify(state);
  EXPECT_TRUE(result.empty());
}

TEST_F(StateStoreTest, MultipleCreatesAndVerifies_DoesNotLeak) {
  std::vector<std::string> states;
  for (int i = 0; i < 5; ++i) {
    states.push_back(store_->create("verifier" + std::to_string(i)));
  }

  for (const auto& state : states) {
    auto result = store_->verify(state);
    EXPECT_FALSE(result.empty());
  }

  // Все должны быть удалены
  for (const auto& state : states) {
    auto result = store_->verify(state);
    EXPECT_TRUE(result.empty());
  }
}

TEST_F(StateStoreTest, CleanupExpired_RemovesOnlyExpired) {
  config_.expiry_duration = 100ms;
  store_ = std::make_unique<StateStore>(config_);

  auto state1 = store_->create("long_verifier");
  std::this_thread::sleep_for(50ms);
  auto state2 = store_->create("short_verifier");

  // Подделываем время у первой записи, чтобы она истекла
  {
    std::unique_lock lock(get_store_mutex());
    get_store_storage().at(state1).expiry = std::chrono::system_clock::now() - 1s;
  }

  // Создаем новую запись — вызовет cleanup_expired()
  auto state3 = store_->create("third_verifier");

  EXPECT_TRUE(store_->verify(state1).empty());   // Удалена как просроченная
  EXPECT_FALSE(store_->verify(state2).empty());  // Актуальна
  EXPECT_FALSE(store_->verify(state3).empty());  // Новая
}

TEST_F(StateStoreTest, CleanupOldest_RemovesCorrectAmount) {
  config_.max_entries = 3;
  store_ = std::make_unique<StateStore>(config_);

  auto state1 = store_->create("verifier1");
  auto state2 = store_->create("verifier2");
  auto state3 = store_->create("verifier3");

  // Подделываем время, чтобы state1 был самым старым
  {
    std::unique_lock lock(get_store_mutex());
    get_store_storage().at(state1).expiry = std::chrono::system_clock::now() + 1s;
    get_store_storage().at(state2).expiry = std::chrono::system_clock::now() + 2s;
    get_store_storage().at(state3).expiry = std::chrono::system_clock::now() + 3s;
  }

  // Добавляем четвертый — вызовет cleanup_oldest
  auto state4 = store_->create("verifier4");

  EXPECT_TRUE(store_->verify(state1).empty());
  EXPECT_FALSE(store_->verify(state2).empty());
  EXPECT_FALSE(store_->verify(state3).empty());
  EXPECT_FALSE(store_->verify(state4).empty());

  // Удалено примерно 10% (но минимум 1), то есть 1 из 3 → 1
  // В данном случае удаляется 1 самая старая по времени истечения
}

}  // namespace bionicpro::openid
