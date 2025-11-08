#include "openid/pkce/token_service_pkce.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <regex>
#include <unordered_map>

#include "mock_state_store.h"
#include "openid/config.h"

namespace bionicpro::openid {
using ::testing::_;
using ::testing::Eq;
using ::testing::Return;

class TokenServicePKCETest : public ::testing::Test {
 protected:
  void SetUp() override {
    config_.keycloak_config.client_id = "test-client";
    config_.keycloak_config.realm = "test-realm";
    config_.keycloak_config.local.host = "keycloak.test";
    config_.keycloak_config.frontend.host = "keycloak.test";
    config_.keycloak_config.local.port = 8080;
    config_.keycloak_config.frontend.port = 8080;
    config_.keycloak_config.local.use_tls = true;
    config_.keycloak_config.frontend.use_tls = true;
    config_.keycloak_config.scopes = {"test1", "test2"};

    config_.host = "public.test";
    config_.port = 3000;
    config_.use_tls = true;

    service_ = std::make_unique<TokenServicePKCE>(config_);
    mock_state_store();
  }

  void mock_state_store() {
    service_->state_store_ =
        std::make_unique<testing::NiceMock<MockStateStore>>(config_.state_store_config);
    mock_state_store_ =
        dynamic_cast<testing::NiceMock<MockStateStore>*>(service_->state_store_.get());
  }

  Config config_;
  testing::NiceMock<MockStateStore>* mock_state_store_;
  std::unique_ptr<TokenServicePKCE> service_;
};

// Помощник: разбор query-параметров
std::map<std::string, std::string> parse_query(const std::string& query) {
  std::map<std::string, std::string> params;
  std::stringstream ss(query);
  std::string pair;
  while (std::getline(ss, pair, '&')) {
    size_t eq = pair.find('=');
    if (eq != std::string::npos) {
      std::string key = pair.substr(0, eq);
      std::string value = pair.substr(eq + 1);
      params[key] = value;
    } else {
      params[pair] = "";
    }
  }
  return params;
}

// Помощник: URL-декодирование (упрощённо)
std::string url_decode(std::string str) {
  std::unordered_map<std::string, std::string> replacements = {{"%2F", "/"},
                                                               {"%3A", ":"},
                                                               {"%3F", "?"},
                                                               {"%3D", "="},
                                                               {"%26", "&"},
                                                               {"%23", "#"},
                                                               {"%2B", "+"},
                                                               {"%25", "%"},
                                                               {"%40", "@"},
                                                               {"%2f", "/"},
                                                               {"%3a", ":"},
                                                               {"%3f", "?"},
                                                               {"%3d", "="},
                                                               {"%2b", "+"}};
  for (const auto& [from, to] : replacements) {
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
      str.replace(pos, from.length(), to);
      pos += to.length();
    }
  }
  return str;
}

TEST_F(TokenServicePKCETest, FullUrl_ValidParameters) {
  // Ожидаем, что state_store.create() вернёт фиксированный state
  EXPECT_CALL(*mock_state_store_, create(_)).WillOnce(Return("mock-state-123"));

  std::string url = service_->create_authorization_url();

  // Проверим, что URL не пустой и содержит нужные части
  EXPECT_TRUE(
      url.find("https://keycloak.test:8080/realms/test-realm/protocol/openid-connect/auth?") == 0)
      << "URL does not start with expected authorization endpoint. Got: " << url;

  // Выделим query часть
  size_t query_start = url.find('?');
  ASSERT_NE(query_start, std::string::npos);
  std::string query = url.substr(query_start + 1);

  auto params = parse_query(query);

  // Проверим обязательные параметры
  EXPECT_EQ(params["client_id"], "test-client");
  EXPECT_EQ(params["response_type"], "code");
  EXPECT_EQ(params["scope"], "test1%20test2");
  EXPECT_EQ(params["code_challenge_method"], "S256");

  // redirect_uri должна быть закодирована
  EXPECT_EQ(url_decode(params["redirect_uri"]),
            std::string("https://public.test:3000") + Config::Endpoints::KEYCLOAK_CALLBACK.data());

  // state
  EXPECT_EQ(params["state"], "mock-state-123");

  // code_challenge — должен быть длиной 43 (base64url(SHA256(verifier)))
  EXPECT_EQ(params["code_challenge"].length(), 43) << "code_challenge must be 43 chars (base64url)";
  EXPECT_TRUE(std::all_of(params["code_challenge"].begin(),
                          params["code_challenge"].end(),
                          [](char c) {
                            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9') || c == '-' || c == '_';
                          }))
      << "code_challenge must be base64url-encoded";
}

TEST_F(TokenServicePKCETest, CodeChallenge_GeneratedOnEachCall) {
  EXPECT_CALL(*mock_state_store_, create(_)).WillRepeatedly(Return("fixed-state"));

  std::string url1 = service_->create_authorization_url();
  std::string url2 = service_->create_authorization_url();

  size_t q1 = url1.find('?'), q2 = url2.find('?');
  auto params1 = parse_query(url1.substr(q1 + 1));
  auto params2 = parse_query(url2.substr(q2 + 1));

  EXPECT_NE(params1["code_challenge"], params2["code_challenge"])
      << "code_challenge should be different on each call (new PKCE pair)";
}

TEST_F(TokenServicePKCETest, State_PropagatedCorrectly) {
  EXPECT_CALL(*mock_state_store_, create(_)).WillOnce(Return("custom-state-token"));

  std::string url = service_->create_authorization_url();
  auto params = parse_query(url.substr(url.find('?') + 1));

  EXPECT_EQ(params["state"], "custom-state-token");
}

TEST_F(TokenServicePKCETest, RedirectUri_EncodedCorrectly) {
  // config_.service_base_path = "/my/custom/path";

  service_ = std::make_unique<TokenServicePKCE>(config_);
  mock_state_store();

  EXPECT_CALL(*mock_state_store_, create(_)).WillOnce(Return("state"));

  std::string url = service_->create_authorization_url();
  auto params = parse_query(url.substr(url.find('?') + 1));

  std::string expected_encoded = "https%3a%2f%2fpublic.test%3a3000%2fauth%2fkeycloak%2fcallback";
  EXPECT_EQ(params["redirect_uri"], expected_encoded);
}

// Крайний случай: client_id с особыми символами (хотя в реальности не должен)
TEST_F(TokenServicePKCETest, ClientId_WithSpecialChars_Encoded) {
  config_.keycloak_config.client_id = "client@company#1";
  service_ = std::make_unique<TokenServicePKCE>(config_);
  mock_state_store();

  EXPECT_CALL(*mock_state_store_, create(_)).WillOnce(Return("state"));

  std::string url = service_->create_authorization_url();
  auto params = parse_query(url.substr(url.find('?') + 1));

  EXPECT_EQ(url_decode(params["client_id"]), "client@company#1");
}

// Генерация code_challenge: проверим, что генерируется валидная строка
TEST_F(TokenServicePKCETest, CodeChallenge_ValidCharsOnly) {
  EXPECT_CALL(*mock_state_store_, create(_)).WillOnce(Return("state"));

  std::string url = service_->create_authorization_url();
  auto params = parse_query(url.substr(url.find('?') + 1));
  std::string challenge = params["code_challenge"];

  EXPECT_FALSE(challenge.empty());
  EXPECT_EQ(challenge.find(' '), std::string::npos) << "No spaces";
  EXPECT_EQ(challenge.find('+'), std::string::npos) << "No +";
  EXPECT_EQ(challenge.find('/'), std::string::npos) << "No /";
  EXPECT_EQ(challenge.find('='), std::string::npos) << "No =";
  // Должны быть только: a-z, A-Z, 0-9, -, _
  for (char c : challenge) {
    SCOPED_TRACE(c);
    EXPECT_TRUE((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                c == '-' || c == '_')
        << "Invalid char in code_challenge: " << c;
  }
}

}  // namespace bionicpro::openid
