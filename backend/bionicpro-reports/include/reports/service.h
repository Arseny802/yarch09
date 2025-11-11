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

namespace bionicpro::reports {

class Service {
 public:
  Service(ServiceConfig&& config);
  ~Service();

  void start();
  void stop();

  crow::response health(const crow::request& request) const;
  crow::response reports(const crow::request& request) const;

 private:
  ServiceConfig config_;
  std::unique_ptr<crow::App<crow::CORSHandler, crow::CookieParser>> app_;
  std::unique_ptr<openid::TokenService> token_service_;
  std::unique_ptr<class UserMapper> user_mapper_;
  std::unique_ptr<class ReportLoader> report_loader_;
};

}  // namespace bionicpro::reports
