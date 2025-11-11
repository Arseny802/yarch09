#pragma once
#include <fmt/format.h>

#include <string>
#include <vector>

namespace bionicpro::openid {

struct Keycloak {
  std::string host = "localhost";
  int port = 8080;
  bool use_tls = false;

  std::string get_base_url() const;
};

struct KeycloakConfig {
  Keycloak frontend;
  Keycloak local;

  std::string realm = "reports-realm";
  std::string client_id{};
  std::string client_secret{};

  std::string get_scope_string() const;
  std::vector<std::string> scopes{"openid", "email", "profile"};
};

}  // namespace bionicpro::openid
