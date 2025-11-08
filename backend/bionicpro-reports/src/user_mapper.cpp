#include "reports/user_mapper.h"

#include <kafka/KafkaConsumer.h>
#include <spdlog/spdlog.h>

#include <mutex>
#include <nlohmann/json.hpp>
#include <shared_mutex>

#include "nlohmann/json_fwd.hpp"

namespace bionicpro::reports {

UserMapper::UserMapper(const KafkaConfig& kafka_config) : kafka_config_(kafka_config) {
}
UserMapper::~UserMapper() {
  stop();
}

void UserMapper::start() {
  if (!running_.exchange(true)) {
    thread_ = std::make_unique<std::thread>(&UserMapper::work, this);
  }
}

void UserMapper::stop() {
  running_.store(false);
}

UserMapper::UserId UserMapper::get_user_id(const std::string& email,
                                           std::error_code& error) const noexcept {
  std::shared_lock lock(user_map_mutex_);
  const auto found_user = user_map_.find(email);
  if (found_user == user_map_.end()) {
    error = std::make_error_code(std::errc::invalid_argument);
    return 0;
  }

  return found_user->second;
}

UserMapper::OptionalUserId UserMapper::get_user_id(const std::string& email) const noexcept {
  std::shared_lock lock(user_map_mutex_);
  const auto found_user = user_map_.find(email);
  if (found_user == user_map_.end()) {
    return std::nullopt;
  }

  return found_user->second;
}

void UserMapper::work() {
  const kafka::Properties props({{"bootstrap.servers", {kafka_config_.kafka_brokers}}});
  kafka::Topics topics{kafka_config_.kafka_topics.cbegin(), kafka_config_.kafka_topics.cend()};
  kafka::clients::consumer::KafkaConsumer consumer(props);

  spdlog::info("Starting to consume kafka with settings: {}", props.toString());
  for (const auto& topic : topics) {
    spdlog::info("Starting to consume from topic: '{}'.", topic);
  }

  consumer.subscribe(topics);

  while (running_) {
    try {
      auto records = consumer.poll(std::chrono::seconds(5));

      decltype(user_map_) user_map_buffer;
      for (const auto& record : records) {
        if (record.error()) {
          spdlog::warn("Error while consuming: {}", record.toString());
          continue;
        }

        const nlohmann::json json = nlohmann::json::parse(record.value().toString());
        UserId id = json["id"];
        std::string email = json["email"];
        spdlog::debug("Got new user info: email '{}', id {}.", email, id);
        user_map_buffer[std::move(email)] = id;
      }

      spdlog::info("Inserting {} records to user_map from kafka.", user_map_buffer.size());
      if (!user_map_buffer.empty()) {
        std::unique_lock lock(user_map_mutex_);
        user_map_.insert(user_map_buffer.begin(), user_map_buffer.end());
      }
    } catch (const std::exception& e) {
      spdlog::error("Error while consuming: {}", e.what());
    }
  }

  consumer.close();
}

}  // namespace bionicpro::reports
