#pragma once

#include <chrono>
#include <nlohmann/json.hpp>
#include <string>

namespace bionicpro::openid {

struct JWToken {
  std::string access_token;
  std::string refresh_token;
  std::string id_token;
  std::string token_type;
  int expires_in{0};
  int refresh_expires_in{0};

  std::string error{};
  std::string error_description{};

  long long created_access_tp = 0;
  long long created_refresh_tp =
      std::chrono::duration_cast<std::chrono::seconds>(
          std::chrono::system_clock::time_point::max().time_since_epoch())
          .count();

  bool is_success() const;
  std::string error_to_json() const;

  bool is_expired_access_token(
      std::chrono::system_clock::time_point current_time = std::chrono::system_clock::now()) const;
  bool is_expired_refresh_token(
      std::chrono::system_clock::time_point current_time = std::chrono::system_clock::now()) const;

  NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(JWToken, access_token, refresh_token, id_token,
                                              token_type, expires_in, refresh_expires_in,
                                              created_access_tp, created_refresh_tp)
};

}  // namespace bionicpro::openid
