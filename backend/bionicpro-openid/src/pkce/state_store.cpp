#include "openid/pkce/state_store.h"

#include <picosha2.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <mutex>
#include <random>
#include <ranges>
#include <set>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "openid/pkce/state_store_config.h"
#include "openid/utils.h"

namespace bionicpro::openid {

StateStore::StateStore(const StateStoreConfig& config) : config_(config) {
  spdlog::debug("StateStore initialized with:");
  spdlog::debug("  Expiry duration: {}s", config.expiry_duration.count());
  spdlog::debug("  Max entries: {}", config.max_entries);
  spdlog::debug("  Cryptographic verification: {}",
                config.enable_cryptographic_verification ? "enabled" : "disabled");
}
StateStore::~StateStore() = default;

std::string StateStore::create(std::string_view code_verifier) {
  cleanup_expired();

  if (store_.size() >= config_.max_entries) {
    spdlog::warn("StateStore: Max entries reached, clearing oldest entries");
    cleanup_oldest();
  }

  auto state = generate_random_state();
  auto now = std::chrono::system_clock::now();
  auto entry = StateEntry{std::string(code_verifier),
                          now + config_.expiry_duration,
                          config_.enable_cryptographic_verification
                              ? create_hash(state + std::string(code_verifier))
                              : std::string{}};

  std::unique_lock lock(store_mutex_);
  store_.emplace(state, std::move(entry));
  return state;
}

std::string StateStore::verify(std::string_view state) {
  cleanup_expired();

  std::unique_lock lock(store_mutex_);
  auto it = store_.find(std::string(state));

  if (it == store_.end()) {
    spdlog::debug("State not found: {}", state);
    return {};
  }

  auto& entry = it->second;

  if (std::chrono::system_clock::now() > entry.expiry) {
    spdlog::warn("State expired: {}", state);
    store_.erase(it);
    return {};
  }

  if (config_.enable_cryptographic_verification) {
    std::string current_hash = create_hash(std::string(state) + entry.code_verifier);
    if (current_hash != entry.hash) {
      spdlog::error("State verification failed: hash mismatch");
      store_.erase(it);
      return {};
    }
  }

  auto verifier = std::move(entry.code_verifier);
  store_.erase(it);
  return verifier;
}

std::string StateStore::create_hash(const std::string& input) {
  return picosha2::hash256_hex_string(input);
}

std::string StateStore::generate_random_state() {
  return generate_random_string(32);
}

void StateStore::cleanup_expired() {
  std::unique_lock lock(store_mutex_);
  auto now = std::chrono::system_clock::now();

  const auto count =
      std::erase_if(store_, [now](const auto& pair) { return pair.second.expiry < now; });

  if (count) {
    spdlog::debug("Erased {} expired codes from store,", count);
  }
}

void StateStore::cleanup_oldest() {
  std::unique_lock lock(store_mutex_);
  if (store_.size() < config_.max_entries) {
    return;
  }

  size_t to_remove = std::max<size_t>(1, store_.size() / 10);
  decltype(decltype(store_)::value_type::second_type::expiry) least_time_point;
  {
    std::set<decltype(least_time_point)> time_points;
    std::transform(store_.cbegin(),
                   store_.cend(),
                   std::inserter(time_points, time_points.begin()),
                   [](const auto& key_value) { return key_value.second.expiry; });
    auto time_points_begin = time_points.begin();
    std::advance(time_points_begin, to_remove - 1);
    least_time_point = *time_points_begin;
  }

  const auto erased_count = std::erase_if(store_, [least_time_point](const auto& keyval) {
    return keyval.second.expiry <= least_time_point;
  });

  spdlog::debug("Erased {} oldest elements from StateStore", erased_count);
}

}  // namespace bionicpro::openid
