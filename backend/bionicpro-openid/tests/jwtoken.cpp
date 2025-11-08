#include "openid/jwtoken.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>

namespace bionicpro::openid {
namespace {

using namespace std::chrono;

class JWTokenTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Устанавливаем начальное время (фиксированное для тестов)
    base_time_ = system_clock::time_point(seconds(1000));
    // Перехват времени можно было бы сделать через виртуальные часы, но для простоты — подставляем
    // значения
  }

  system_clock::time_point base_time_;
};

TEST_F(JWTokenTest, IsSuccess_ReturnsTrue_WhenNoError) {
  JWToken token;
  token.error = "";
  token.error_description = "";

  EXPECT_TRUE(token.is_success());
}

TEST_F(JWTokenTest, IsSuccess_ReturnsFalse_WhenErrorIsSet) {
  JWToken token;
  token.error = "invalid_request";

  EXPECT_FALSE(token.is_success());
}

TEST_F(JWTokenTest, IsSuccess_ReturnsFalse_WhenErrorDescriptionIsSet) {
  JWToken token;
  token.error_description = "Token validation failed";

  EXPECT_FALSE(token.is_success());
}

TEST_F(JWTokenTest, IsExpiredAccessToken_ReturnsFalse_WhenNotExpired) {
  JWToken token;
  token.created_access_tp = 1000;  // Был создан в base_time_
  token.expires_in = 3600;         // Действует 1 час

  // Подменим текущее время на 1000 + 1800 (ещё не истёк)
  system_clock::time_point current_time = base_time_ + seconds(1800);
  auto now = []() { return system_clock::time_point(seconds(2800)); };
  // Так как мы не можем подменить system_clock::now(), мы протестируем логику напрямую.
  // В реальности, чтобы избежать зависимости от времени, можно было бы добавить метод-обёртку.

  // Имитируем поведение: текущее время — 2800, токен истекает в 1000 + 3600 = 4600
  EXPECT_FALSE(token.is_expired_access_token(current_time));
}

TEST_F(JWTokenTest, IsExpiredAccessToken_ReturnsTrue_WhenExpired) {
  JWToken token;

  token.created_access_tp = 0;
  token.expires_in = 100;
  auto now_mock = system_clock::time_point(seconds(200));
  EXPECT_TRUE(token.is_expired_access_token(now_mock));

  token.created_access_tp = 0;
  token.expires_in = 10;
  EXPECT_TRUE(token.is_expired_access_token(base_time_));

  token.created_access_tp = 100;
  token.expires_in = 10;
  EXPECT_TRUE(token.is_expired_access_token(base_time_));
}

// Пока протестируем граничные условия, полагаясь на разницу
TEST_F(JWTokenTest, IsExpiredAccessToken_Boundary) {
  JWToken token;
  auto now_epoch =
      std::chrono::duration_cast<std::chrono::seconds>(base_time_.time_since_epoch()).count();

  token.created_access_tp = now_epoch - 100;
  token.expires_in = 50;
  // created + expires_in = now - 100 + 50 = now - 50 → истёк
  EXPECT_TRUE(token.is_expired_access_token(base_time_));

  token.expires_in = 200;
  // now - 100 + 200 = now + 100 → не истёк
  EXPECT_FALSE(token.is_expired_access_token(base_time_));
}

TEST_F(JWTokenTest, IsExpiredRefreshToken_ReturnsFalse_WhenRefreshExpiresInIsZero) {
  JWToken token;
  token.refresh_expires_in = 0;

  EXPECT_FALSE(token.is_expired_refresh_token(base_time_));
}

TEST_F(JWTokenTest, IsExpiredRefreshToken_ReturnsFalse_WhenNotExpired) {
  auto now_epoch =
      std::chrono::duration_cast<std::chrono::seconds>(base_time_.time_since_epoch()).count();

  JWToken token;
  token.created_refresh_tp = now_epoch - 100;
  token.refresh_expires_in = 200;  // истекает через 200 сек

  EXPECT_FALSE(token.is_expired_refresh_token(base_time_));
}

TEST_F(JWTokenTest, IsExpiredRefreshToken_ReturnsTrue_WhenExpired) {
  JWToken token;
  auto now_epoch =
      std::chrono::duration_cast<std::chrono::seconds>(base_time_.time_since_epoch()).count();

  token.created_refresh_tp = now_epoch - 300;
  token.refresh_expires_in = 200;  // истек 100 секунд назад

  EXPECT_TRUE(token.is_expired_refresh_token(base_time_));
}

}  // namespace
}  // namespace bionicpro::openid
