#include "auth/service.h"

#include <crow.h>
#include <crow/middlewares/cookie_parser.h>
#include <crow/middlewares/cors.h>
#include <spdlog/common.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <utility>

#include "authentication_result.h"
#include "openid/pkce/token_service_pkce.h"
#include "openid/utils.h"

namespace bionicpro::auth {

Service::Service(ServiceConfig&& config)
    : config_(std::move(config)),
      app_(std::make_unique<crow::App<crow::CORSHandler, crow::CookieParser>>()) {
  spdlog::set_level(config_.debug ? spdlog::level::debug : spdlog::level::info);
  app_->loglevel(config_.debug ? crow::LogLevel::Debug : crow::LogLevel::Info);

  app_->port(config_.port).multithreaded().concurrency(config_.concurrency);
  app_->get_middleware<crow::CORSHandler>()
      .global()
      .headers("X-Custom-Header", "Upgrade-Insecure-Requests")
      .methods("POST"_method, "GET"_method)
      .prefix("/auth")
      .origin("http://localhost:3000")
      .allow_credentials()
      .prefix("/")
      .ignore();
  configure_routes();
  token_service_ = std::make_unique<openid::TokenServicePKCE>(config_);
}

Service::~Service() = default;

void Service::start() {
  app_->run();
}

void Service::stop() {
  if (app_) {
    app_->stop();
  }
}

crow::response Service::health() const {
  return crow::response(200,
                        "application/json",
                        "{\"status\": true, \"service\": \"bionicpro_auth\"}");
}

crow::response Service::auth_status(const crow::request& request) const {
  const auto make_response = [&](bool success, std::string_view error_description) {
    const std::string status = success ? "true" : "false";
    spdlog::info("isAuthenticated: {}. Description: {}.", status, error_description);
    AuthentificationResult result;
    result.isAuthenticated = success;
    result.error = (success ? "" : "Unauthorized");
    result.details = error_description;
    crow::response response(200, "application/json", nlohmann::json(result).dump());
    set_security_headers(response);
    return response;
  };

  crow::CookieParser::context& cookie_context = app_->get_context<crow::CookieParser>(request);
  const std::string access_token = cookie_context.get_cookie("access_token");
  auto jwt = token_service_->load_token_with_check(access_token);
  if (!jwt.is_success()) {
    return make_response(false, jwt.error_description);
  }
  cookie_context.set_cookie("access_token", jwt.access_token)
      .path("/")
      .max_age(3600)
      .domain("")
      .same_site(crow::CookieParser::Cookie::SameSitePolicy::Lax)
      .httponly()
      .secure();

  return make_response(true, "Access token is valid");
}

crow::response Service::auth_login(const crow::request& request) const {
  try {
    crow::response response(302);
    std::string authorization_url = token_service_->create_authorization_url();
    spdlog::info("Moving user to {}", authorization_url);

    response.set_header("Location", std::move(authorization_url));
    set_security_headers(response);
    return response;
  } catch (const std::exception& e) {
    spdlog::error("Authorization error: {}", e.what());
  }
  return crow::response(500, "Internal server error");
}

crow::response Service::auth_keycloak_callback(const crow::request& request) const {
  auto pkce_strategy = dynamic_cast<openid::TokenServicePKCE*>(token_service_.get());
  if (!pkce_strategy) {
    spdlog::critical("Only PKCE strategy is supported!");
    return crow::response(500, "Internal server error");
  }

  auto params = request.url_params;
  std::string state = params.get("state");
  std::string code = params.get("code");

  if (params.get("error")) {
    auto error = params.get("error");
    spdlog::error("Keycloak error: {}", error);
    crow::response response(302);
    response.set_header("Location", "/auth/error?error=" + openid::url_encode(error));
    set_security_headers(response);
    return response;
  }

  if (state.empty() || code.empty()) {
    spdlog::warn("Missing state or code");
    crow::response response(302);
    response.set_header("Location", "/auth/error?error=invalid_callback");
    set_security_headers(response);
    return response;
  }

  auto token_result = pkce_strategy->handle_callback(code, state);

  if (!token_result.is_success()) {
    spdlog::error("Token exchange failed: {}", token_result.error_description);
    crow::response response(302);
    response.set_header("Location",
                        "/auth/error?error=" + openid::url_encode(token_result.error_description));
    set_security_headers(response);
    return response;
  }

  crow::CookieParser::context& cookie_context = app_->get_context<crow::CookieParser>(request);
  cookie_context.set_cookie("access_token", token_result.access_token)
      .path("/")
      .max_age(3600)
      .domain("")
      .same_site(crow::CookieParser::Cookie::SameSitePolicy::Lax)
      .httponly()
      .secure();

  crow::response response(302);
  response.set_header("Location", "http://localhost:3000/");
  set_security_headers(response);

  return response;
}

crow::response Service::auth_error(const crow::request& request) const {
  auto params = request.url_params;
  std::string error = params.get("error") ? params.get("error") : "Unknown error";

  crow::response response(400);
  response.body = "Authentication failed: " + error;
  set_security_headers(response);
  return response;
}

void Service::configure_routes() {
  auto& app = *app_;

  CROW_ROUTE(app, "/health").methods(crow::HTTPMethod::Get)(std::bind(&Service::health, this));
  CROW_ROUTE(app, "/auth/status")
      .methods(crow::HTTPMethod::Get)(
          std::bind(&Service::auth_status, this, std::placeholders::_1));
  CROW_ROUTE(app, "/auth/login")
      .methods(crow::HTTPMethod::Get)(std::bind(&Service::auth_login, this, std::placeholders::_1));
  CROW_ROUTE(app, "/auth/keycloak/callback")
      .methods(crow::HTTPMethod::Get)(
          std::bind(&Service::auth_keycloak_callback, this, std::placeholders::_1));
  CROW_ROUTE(app, "/auth/error")
      .methods(crow::HTTPMethod::Get)(std::bind(&Service::auth_error, this, std::placeholders::_1));
}

void Service::set_security_headers(crow::response& resp) const {
  resp.set_header("Cache-Control", "no-cache, no-store, max-age=0, must-revalidate");
  resp.set_header("Pragma", "no-cache");
  resp.set_header("Expires", "0");
  resp.set_header("X-Content-Type-Options", "nosniff");
  resp.set_header("X-Frame-Options", "DENY");
  resp.set_header("X-XSS-Protection", "1; mode=block");
}

}  // namespace bionicpro::auth
