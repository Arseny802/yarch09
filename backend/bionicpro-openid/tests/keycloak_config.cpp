#include "openid/keycloak_config.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sstream>
#include <vector>

namespace bionicpro::openid {
namespace {

using ::testing::Eq;
using ::testing::HasSubstr;
using ::testing::StartsWith;

// Тесты для Keycloak::get_base_url

TEST(KeycloakTest, HttpBaseUrl) {
  Keycloak kc;
  kc.host = "localhost";
  kc.port = 8080;
  kc.use_tls = false;

  EXPECT_EQ(kc.get_base_url(), "http://localhost:8080");
}

TEST(KeycloakTest, HttpsBaseUrl) {
  Keycloak kc;
  kc.host = "auth.example.com";
  kc.port = 443;
  kc.use_tls = true;

  EXPECT_EQ(kc.get_base_url(), "https://auth.example.com:443");
}

TEST(KeycloakTest, EmptyHost) {
  Keycloak kc;
  kc.host = "";
  kc.port = 8080;
  kc.use_tls = false;

  EXPECT_EQ(kc.get_base_url(), "http://:8080");
  // Хотя это некорректный URL, но формат должен быть соблюдён
}

TEST(KeycloakTest, PortZero) {
  Keycloak kc;
  kc.host = "localhost";
  kc.port = 0;
  kc.use_tls = false;

  EXPECT_EQ(kc.get_base_url(), "http://localhost:0");
}

TEST(KeycloakTest, DefaultValues) {
  Keycloak kc;
  // Проверяем значения по умолчанию
  EXPECT_EQ(kc.host, "localhost");
  EXPECT_EQ(kc.port, 8080);
  EXPECT_FALSE(kc.use_tls);
  EXPECT_EQ(kc.get_base_url(), "http://localhost:8080");
}

// Тесты для KeycloakConfig::get_scope_string

TEST(KeycloakConfigTest, DefaultScopesString) {
  KeycloakConfig config;
  EXPECT_EQ(config.get_scope_string(), "openid email profile");
}

TEST(KeycloakConfigTest, SingleScope) {
  KeycloakConfig config;
  config.scopes = {"custom"};
  EXPECT_EQ(config.get_scope_string(), "custom");
}

TEST(KeycloakConfigTest, EmptyScopes) {
  KeycloakConfig config;
  config.scopes = {};
  EXPECT_EQ(config.get_scope_string(), "");
}

TEST(KeycloakConfigTest, MultipleScopesWithSpaces) {
  KeycloakConfig config;
  config.scopes = {"a", "b", "c", "d"};
  EXPECT_EQ(config.get_scope_string(), "a b c d");
}

TEST(KeycloakConfigTest, ScopeWithSpecialCharacters) {
  KeycloakConfig config;
  config.scopes = {"openid", "api/read", "custom scope"};  // Пробелы и слэши
  EXPECT_EQ(config.get_scope_string(), "openid api/read custom scope");
}

// Комплексный тест: проверка всей структуры
TEST(KeycloakConfigTest, FullConfigIntegrity) {
  KeycloakConfig config;

  // Проверка значений по умолчанию
  EXPECT_EQ(config.realm, "reports-realm");
  EXPECT_EQ(config.client_id, "");
  EXPECT_EQ(config.frontend.host, "localhost");
  EXPECT_EQ(config.frontend.port, 8080);
  EXPECT_FALSE(config.frontend.use_tls);

  EXPECT_EQ(config.local.host, "localhost");
  EXPECT_EQ(config.local.port, 8080);
  EXPECT_FALSE(config.local.use_tls);

  // Проверка URL
  EXPECT_EQ(config.frontend.get_base_url(), "http://localhost:8080");
  EXPECT_EQ(config.local.get_base_url(), "http://localhost:8080");

  // Проверка scope
  EXPECT_EQ(config.get_scope_string(), "openid email profile");
}

}  // namespace
}  // namespace bionicpro::openid
