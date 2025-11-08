#pragma once
#include <string>
#include <string_view>

#include "jwtoken.h"
#include "redis_config.h"

namespace bionicpro::openid {

class TokenStorage final {
 public:
  TokenStorage(const RedisConfig& config);
  ~TokenStorage();

  JWToken load_token(const std::string& access_token) const;
  void store_token(const JWToken& full_token) const;
  void drop_token(const std::string& access_token) const;

 private:
  const RedisConfig& config_;
};

}  // namespace bionicpro::openid
