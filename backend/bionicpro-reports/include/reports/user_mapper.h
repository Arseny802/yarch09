#pragma once
#include <fmt/format.h>

#include <atomic>
#include <memory>
#include <optional>
#include <set>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <unordered_map>

#include "kafka_config.h"

namespace bionicpro::reports {

struct UserMapper {
  using UserId = long long;
  using OptionalUserId = std::optional<UserId>;

  UserMapper(const KafkaConfig& kafka_config);
  ~UserMapper();

  void start();
  void stop();

  UserId get_user_id(const std::string& email, std::error_code& error) const noexcept;
  OptionalUserId get_user_id(const std::string& email) const noexcept;

 private:
  void work();

  std::atomic_bool running_;
  std::unique_ptr<std::thread> thread_;

  std::string kafka_brokers_;
  std::set<std::string> kafka_topics_;
  const KafkaConfig& kafka_config_;

  // Map from user email to user_id
  std::unordered_map<std::string, UserId> user_map_;
  mutable std::shared_mutex user_map_mutex_;
};

}  // namespace bionicpro::reports
