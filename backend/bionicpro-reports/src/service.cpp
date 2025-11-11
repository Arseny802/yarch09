#include "reports/service.h"

#include <crow.h>
#include <crow/middlewares/cookie_parser.h>
#include <crow/middlewares/cors.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <utility>

#include "openid/jwtoken.h"
#include "openid/token_service.h"
#include "reports/report_loader.h"
#include "reports/user_mapper.h"

namespace bionicpro::reports {

Service::Service(ServiceConfig&& config)
    : config_(std::move(config)),
      app_(std::make_unique<crow::App<crow::CORSHandler, crow::CookieParser>>()) {
  app_->port(config_.port).multithreaded().concurrency(config_.concurrency);
  auto& cors = app_->get_middleware<crow::CORSHandler>();
  cors.global()
      .headers("X-Custom-Header", "Upgrade-Insecure-Requests")
      .methods("POST"_method, "GET"_method)
      .prefix("/api")
      .origin("http://localhost:3000")
      .allow_credentials()
      .prefix("/")
      .ignore();

  app_->loglevel(config_.debug ? crow::LogLevel::Debug : crow::LogLevel::Info);
  spdlog::set_level(config_.debug ? spdlog::level::debug : spdlog::level::info);
  token_service_ = std::make_unique<openid::TokenService>(config_);
  user_mapper_ = std::make_unique<UserMapper>(config_.kafka_config);
  report_loader_ = std::make_unique<ReportLoader>(config_.minio_config);
}

Service::~Service() = default;

void Service::start() {
  auto& app = *app_;

  CROW_ROUTE(app, "/health")
      .methods(crow::HTTPMethod::Get)(std::bind(&Service::health, this, std::placeholders::_1));
  CROW_ROUTE(app, "/api/reports")
      .methods(crow::HTTPMethod::Get)(std::bind(&Service::reports, this, std::placeholders::_1));

  user_mapper_->start();
  app_->run();
}

void Service::stop() {
  if (app_) {
    app_->stop();
  }
}

crow::response Service::health(const crow::request& request) const {
  return crow::response(200, "application/json", "{\"status\": true, \"service\": \"reports\"}");
}

crow::response Service::reports(const crow::request& request) const {
  crow::CookieParser::context& cookie_context = app_->get_context<crow::CookieParser>(request);
  const std::string access_token = cookie_context.get_cookie("access_token");
  auto jwt = token_service_->load_token_with_check(access_token);
  if (!jwt.is_success()) {
    return crow::response(401, "application/json", jwt.error_to_json());
  }

  cookie_context.set_cookie("access_token", jwt.access_token)
      .path("/")
      .max_age(3600)
      .domain("")
      .same_site(crow::CookieParser::Cookie::SameSitePolicy::Lax)
      .httponly()
      .secure();

  openid::UserInfo user = token_service_->get_user_info(jwt);
  if (!user.is_success()) {
    return crow::response(401,
                          "aplication/json",
                          "{\"error\": \"Unauthorized\", \"error_description\": \"No user info\"}");
  }

  UserMapper::OptionalUserId user_id = user_mapper_->get_user_id(user.email);
  if (!user_id) {
    return crow::response(401,
                          "aplication/json",
                          "{\"error\": \"Unauthorized\", \"error_description\": \"User is not "
                          "registered yet. Please try again later\"}");
  }
  spdlog::info("Mapped user email '{}' to internal user id {}.", user.email, *user_id);

  ReportLoader::OptionalContent content = report_loader_->load_report(*user_id);
  if (!content) {
    return crow::response(404,
                          "aplication/json",
                          "{\"error\": \"Not found\", \"error_description\": \"Report is not "
                          "available\"}");
  }
  spdlog::info("Loaded user {} report. Length {}.", user.email, content->size());

  crow::response response(std::move(*content));
  auto filename = fmt::format("report_{}_.csv", user.email);
  response.add_header("Content-Type", "text/csv");
  response.add_header("Content-Disposition", "attachment; filename=" + std::move(filename));
  response.add_header("Cache-Control", "no-cache");
  response.code = 200;

  return response;
}

}  // namespace bionicpro::reports
