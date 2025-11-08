#pragma once
#include <memory>
#include <string>
#include <string_view>

#include "config.h"
#include "jwtoken.h"
#include "user_info.h"

namespace bionicpro::openid {

class TokenService {
 public:
  TokenService(const Config& config);
  virtual ~TokenService();

  virtual std::string create_authorization_url() const;

  void refresh_token(JWToken& token) const;
  UserInfo get_user_info(const JWToken& jwt) const;

  JWToken load_token(const std::string& access_token) const;
  JWToken load_token_with_check(const std::string& access_token) const;
  void drop_token(const std::string& access_token) const;

 protected:
  std::string get_authorization_endpoint() const;
  std::string get_token_endpoint() const;
  std::string get_userinfo_endpoint() const;

  const Config& config_;
  std::unique_ptr<class TokenStorage> storage_;
};

}  // namespace bionicpro::openid
