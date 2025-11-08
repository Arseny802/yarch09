#pragma once
#include <memory>
#include <string>

#include "service_config.h"

namespace crow {
template <class... Middlewares>
class Crow;
class CORSHandler;
class CookieParser;
class request;
class response;
template <class... Middlewares>
using App = Crow<Middlewares...>;
}  // namespace crow

namespace bionicpro::openid {
class TokenService;
}  // namespace bionicpro::openid

namespace bionicpro::auth {

class Service final {
 public:
  Service(ServiceConfig&& config);
  ~Service();

  void start();
  void stop();

  crow::response health() const;
  crow::response auth_status(const crow::request& request) const;
  crow::response auth_login(const crow::request& request) const;
  crow::response auth_keycloak_callback(const crow::request& request) const;
  crow::response auth_error(const crow::request& request) const;

 private:
  void configure_routes();
  void set_security_headers(crow::response& resp) const;

  std::unique_ptr<crow::App<crow::CORSHandler, crow::CookieParser>> app_;
  std::unique_ptr<openid::TokenService> token_service_;
  ServiceConfig config_;
};
}  // namespace bionicpro::auth
