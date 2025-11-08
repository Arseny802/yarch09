#include "openid/token_service.h"

#include <cpr/api.h>
#include <fmt/format.h>
#include <spdlog/spdlog.h>

#include <cstddef>
#include <optional>

#include "cpr/bearer.h"
#include "cpr/session.h"
#include "openid/token_storage.h"
#include "openid/user_info.h"
#include "openid/utils.h"

namespace bionicpro::openid {

TokenService::TokenService(const Config& config)
    : config_(config), storage_(std::make_unique<TokenStorage>(config.redis_config)) {
}

TokenService::~TokenService() = default;

// TODO: add support for custom endpoints by /realms/{realm-name}/.well-known/openid-configuration
std::string TokenService::get_authorization_endpoint() const {
  return fmt::format("{}/realms/{}/protocol/openid-connect/auth",
                     config_.keycloak_config.frontend.get_base_url(),
                     config_.keycloak_config.realm);
}

std::string TokenService::get_token_endpoint() const {
  return fmt::format("{}/realms/{}/protocol/openid-connect/token",
                     config_.keycloak_config.local.get_base_url(),
                     config_.keycloak_config.realm);
}

std::string TokenService::get_userinfo_endpoint() const {
  return fmt::format("{}/realms/{}/protocol/openid-connect/userinfo",
                     config_.keycloak_config.local.get_base_url(),
                     config_.keycloak_config.realm);
}

void TokenService::refresh_token(JWToken& token) const {
  const cpr::Header headers{{"Content-Type", "application/x-www-form-urlencoded"},
                            {"Accept", "application/json"}};

  const cpr::Body body = {"client_id=" + url_encode(config_.keycloak_config.client_id),
                          // "client_secret" + "40cc097b-2a57-4c17-b36a-8fdf3fc2d578",
                          "&grant_type=refresh_token",
                          "&refresh_token=" + url_encode(token.refresh_token),
                          "&scope=" + url_encode(config_.keycloak_config.get_scope_string())};

  const std::string token_endpoint = get_token_endpoint();
  spdlog::debug(
      "Token request details:\n"
      "- Endpoint: {}\n"
      "- Body: {}",
      token_endpoint,
      body.str());

  const auto tp_utc{std::chrono::system_clock::now()};
  try {
    auto response = cpr::Post(cpr::Url(token_endpoint), headers, body);

    spdlog::debug(
        "Token response:\n"
        "- Status: {}\n"
        "- Body: {}",
        response.status_code,
        response.text);

    if (response.status_code != 200) {
      try {
        auto error_json = nlohmann::json::parse(response.text);
        token.error = error_json.value("error", "unknown_error");
        token.error_description = error_json.value("error_description", "Unknown error");
      } catch (...) {
        token.error = "http_error";
        token.error_description =
            "Token exchange failed with status " + std::to_string(response.status_code);
      }
      return;
    }

    const auto previous_token = token.access_token;
    const auto previous_created_refresh_tp = token.created_refresh_tp;
    token = nlohmann::json::parse(response.text).get<JWToken>();
    token.created_access_tp =
        std::chrono::duration_cast<std::chrono::seconds>(tp_utc.time_since_epoch()).count();
    token.created_refresh_tp = previous_created_refresh_tp;

    spdlog::info(
        "Token:\n"
        "- access_token: {}\n"
        "- refresh_token: {}\n"
        "- token_type: {}\n"
        "- expires_in: {}\n"
        "- refresh_expires_in: {}",
        token.access_token,
        token.refresh_token,
        token.token_type,
        token.expires_in,
        token.refresh_expires_in);
    storage_->store_token(token);
    drop_token(previous_token);

  } catch (const std::exception& e) {
    spdlog::error("Exception during token exchange: {}", e.what());
    token.error = "exception";
    token.error_description = std::string("Token exchange failed: ") + e.what();
  }
}

UserInfo TokenService::get_user_info(const JWToken& jwt) const {
  const std::string endpoint = get_userinfo_endpoint();
  spdlog::debug(
      "UserInfo request details:\n"
      "- Endpoint: {}\n"
      "- Bearer token: {}",
      endpoint,
      jwt.access_token);

  UserInfo result;
  cpr::Session session;
  session.SetUrl(endpoint);
  session.SetHeader({{"Accept", "application/json"}});
  session.SetBearer(cpr::Bearer(jwt.access_token));
  try {
    auto response = session.Get();
    spdlog::debug(
        "UserInfo response:\n"
        "- Status: {}\n"
        "- Body: {}",
        response.status_code,
        response.text);

    if (response.status_code != 200) {
      try {
        auto error_json = nlohmann::json::parse(response.text);
        result.error = error_json.value("error", "unknown_error");
        result.error_description = error_json.value("error_description", "Unknown error");
      } catch (...) {
        result.error = "http_error";
        result.error_description =
            "Token exchange failed with status " + std::to_string(response.status_code);
      }
      return result;
    }

    result = nlohmann::json::parse(response.text).get<UserInfo>();

    spdlog::info(
        "User info:\n"
        "- sub: {}\n"
        "- name: {}\n"
        "- preferred_username: {}\n"
        "- email: {}",
        result.sub,
        result.name,
        result.preferred_username,
        result.email);
  } catch (const std::exception& e) {
    spdlog::error("Exception during token exchange: {}", e.what());
    result.error = "exception";
    result.error_description = std::string("Token exchange failed: ") + e.what();
  }

  return result;
}

std::string TokenService::create_authorization_url() const {
  return {};
}

JWToken TokenService::load_token(const std::string& access_token) const {
  return storage_->load_token(access_token);
}

JWToken TokenService::load_token_with_check(const std::string& access_token) const {
  openid::JWToken jwt;
  if (access_token.empty()) {
    jwt.error = "Unauthorized";
    jwt.error_description = "No access token";
    return jwt;
  }

  jwt = load_token(access_token);
  if (!jwt.is_success()) {
    jwt.error = "Unauthorized";
    jwt.error_description = "Invalid access token";
    return jwt;
  }

  if (jwt.is_expired_refresh_token()) {
    jwt.error = "Unauthorized";
    jwt.error_description = "Expired refresh token";
    return jwt;
  }

  if (jwt.is_expired_access_token()) {
    refresh_token(jwt);
    if (!jwt.is_success()) {
      jwt.error = "Unauthorized";
      jwt.error_description = "Failed to refresh token";
      return jwt;
    }
  }

  return jwt;
}

void TokenService::drop_token(const std::string& access_token) const {
  storage_->drop_token(access_token);
}

}  // namespace bionicpro::openid
