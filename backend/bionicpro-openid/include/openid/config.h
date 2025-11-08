#pragma once
#include <fmt/format.h>

#include <memory>
#include <string>
#include <string_view>

#include "keycloak_config.h"
#include "pkce/state_store_config.h"
#include "redis_config.h"

namespace bionicpro::openid {

struct Config {
  std::string host = "localhost";
  int port = 8081;
  bool use_tls = false;

  KeycloakConfig keycloak_config;
  RedisConfig redis_config;
  StateStoreConfig state_store_config;

  struct Endpoints {
    static constexpr std::string_view KEYCLOAK_CALLBACK = "/auth/keycloak/callback";
  };

  std::string get_service_uri(std::string_view path) const {
    return fmt::format("{}://{}:{}{}", (use_tls ? "https" : "http"), host, port, path);
  }

  const int concurrency = 4;
};

}  // namespace bionicpro::openid
