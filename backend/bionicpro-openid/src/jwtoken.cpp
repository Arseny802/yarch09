#include "openid/jwtoken.h"

#include <chrono>
#include <unordered_map>

namespace bionicpro::openid {

bool JWToken::is_success() const {
  return error.empty() && error_description.empty();
}
std::string JWToken::error_to_json() const {
  const std::unordered_map<std::string, std::string> maped_error = {
      {"error", error},
      {"error_description", error_description}};
  return nlohmann::json(maped_error).dump();
}

bool JWToken::is_expired_access_token(std::chrono::system_clock::time_point current_time) const {
  std::chrono::system_clock::time_point end_tp(std::chrono::seconds(created_access_tp) +
                                               std::chrono::seconds(expires_in));
  return current_time >= end_tp;
}

bool JWToken::is_expired_refresh_token(std::chrono::system_clock::time_point current_time) const {
  if (!refresh_expires_in) {  // can not be expired
    return false;
  }

  std::chrono::system_clock::time_point end_tp(std::chrono::seconds(created_refresh_tp) +
                                               std::chrono::seconds(refresh_expires_in));
  return current_time >= end_tp;
}

}  // namespace bionicpro::openid
