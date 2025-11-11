
#include "openid/token_storage.h"

#include <spdlog/spdlog.h>
#include <sw/redis++/redis++.h>

namespace bionicpro::openid {

TokenStorage::TokenStorage(const RedisConfig& config) : config_(config) {
}
TokenStorage::~TokenStorage() = default;

void TokenStorage::store_token(const JWToken& full_token) const {
  try {
    auto redis = sw::redis::Redis(config_.get_url());
    auto result_save = redis.set(full_token.access_token, nlohmann::json(full_token).dump());
    spdlog::info("Save access token '{}' in redis result is {}.",
                 full_token.access_token,
                 result_save);

  } catch (const sw::redis::Error& error) {
    spdlog::error("Error on token save to redis: {}", error.what());
  }
}

void TokenStorage::drop_token(const std::string& access_token) const {
  try {
    auto redis = sw::redis::Redis(config_.get_url());
    auto result_del = redis.del(access_token);
    spdlog::info("Remove access token '{}' in redis result is {}.", access_token, result_del);

  } catch (const sw::redis::Error& error) {
    spdlog::error("Error on token save to redis: {}", error.what());
  }
}

JWToken TokenStorage::load_token(const std::string& access_token) const {
  try {
    auto redis = sw::redis::Redis(config_.get_url());
    if (auto response = redis.get(access_token)) {
      spdlog::info("Loaded access token '{}' in redis.", access_token);
      return nlohmann::json::parse(*response).get<JWToken>();
    }
  } catch (const sw::redis::Error& error) {
    spdlog::error("Error on token save to redis: {}", error.what());
  }

  JWToken fail_res;
  fail_res.error = "no-token";
  fail_res.error_description = "Provided token was not found";
  return fail_res;
}

}  // namespace bionicpro::openid
