#include "openid/pkce/token_service_pkce.h"

#include <cpr/api.h>
#include <cpr/session.h>
#include <fmt/format.h>
#include <picosha2.h>
#include <spdlog/spdlog.h>
#include <sw/redis++/redis++.h>

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "openid/config.h"
#include "openid/pkce/state_store.h"
#include "openid/token_storage.h"
#include "openid/utils.h"

namespace bionicpro::openid {

TokenServicePKCE::TokenServicePKCE(const Config& config)
    : TokenService(config), state_store_(std::make_unique<StateStore>(config.state_store_config)) {
}

TokenServicePKCE::~TokenServicePKCE() = default;

std::string TokenServicePKCE::create_authorization_url() const {
  auto [code_verifier, code_challenge] = generate_pkce_pair();
  auto state = state_store_->create(code_verifier);

  return fmt::format(
      "{}?"
      "response_type=code&"
      "client_id={}&"
      "redirect_uri={}&"
      "state={}&"
      "code_challenge={}&"
      "code_challenge_method=S256&"
      "scope={}",
      get_authorization_endpoint(),
      url_encode(config_.keycloak_config.client_id),
      url_encode(config_.get_service_uri(Config::Endpoints::KEYCLOAK_CALLBACK)),
      url_encode(state),
      url_encode(code_challenge),
      url_encode(config_.keycloak_config.get_scope_string()));
}

JWToken TokenServicePKCE::handle_callback(std::string_view code, std::string_view state) {
  auto code_verifier = state_store_->verify(state);
  if (code_verifier.empty()) {
    JWToken error;
    error.error = "invalid_state";
    error.error_description = "State verification failed";
    return error;
  }

  return exchange_code(code, code_verifier, config_.keycloak_config.client_id);
}

JWToken TokenServicePKCE::exchange_code(std::string_view code, std::string_view code_verifier,
                                        std::string_view client_id) {
  const std::string token_endpoint = get_token_endpoint();
  const cpr::Body body = {
      "client_id=" + url_encode(client_id),
      // "client_secret" + "40cc097b-2a57-4c17-b36a-8fdf3fc2d578",
      "&grant_type=authorization_code",
      "&code=" + url_encode(code),
      "&redirect_uri=" + url_encode(config_.get_service_uri(Config::Endpoints::KEYCLOAK_CALLBACK)),
      "&code_verifier=" + url_encode(code_verifier)};

  spdlog::debug(
      "Token request details:\n"
      "- Endpoint: {}\n"
      "- Body: {}",
      token_endpoint,
      body.str());

  cpr::Session session;
  session.SetHeader(
      {{"Content-Type", "application/x-www-form-urlencoded"}, {"Accept", "application/json"}});
  session.SetUrl(token_endpoint);
  session.SetBody(body);

  JWToken result{};
  const auto tp_utc{std::chrono::system_clock::now()};
  try {
    auto response = session.Post();

    spdlog::debug(
        "Token response:\n"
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

    result = nlohmann::json::parse(response.text).get<JWToken>();
    result.created_access_tp =
        std::chrono::duration_cast<std::chrono::seconds>(tp_utc.time_since_epoch()).count();
    result.created_refresh_tp = result.created_access_tp;

    spdlog::info(
        "Token:\n"
        "- access_token: {}\n"
        "- refresh_token: {}\n"
        "- id_token: {}\n"
        "- token_type: {}\n"
        "- expires_in: {}\n"
        "- refresh_expires_in: {}",
        result.access_token,
        result.refresh_token,
        result.id_token,
        result.token_type,
        result.expires_in,
        result.refresh_expires_in);
    storage_->store_token(result);

  } catch (const std::exception& e) {
    spdlog::error("Exception during token exchange: {}", e.what());
    result.error = "exception";
    result.error_description = std::string("Token exchange failed: ") + e.what();
  }

  return result;
}

TokenServicePKCE::PkcePair TokenServicePKCE::generate_pkce_pair() const {
  // Generate code verifier (43-128 chars)
  std::string code_verifier = generate_random_string(43);

  // Calculate SHA256 of verifier
  std::vector<unsigned char> hash(32);
  picosha2::hash256(code_verifier.begin(), code_verifier.end(), hash.begin(), hash.end());

  // Base64URL encode the hash for code challenge
  std::string code_challenge = base64url_encode(std::string(hash.begin(), hash.end()));

  return {code_verifier, code_challenge};
}

}  // namespace bionicpro::openid
