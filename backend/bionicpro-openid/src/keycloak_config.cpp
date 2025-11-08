#include "openid/keycloak_config.h"

#include <fmt/format.h>

#include <iterator>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace bionicpro::openid {

std::string Keycloak::get_base_url() const {
  return fmt::format("{}://{}:{}", (use_tls ? "https" : "http"), host, port);
}

std::string KeycloakConfig::get_scope_string() const {
  if (scopes.empty()) {
    return {};
  }

  return std::accumulate(std::begin(scopes) + 1,
                         std::end(scopes),
                         scopes[0],
                         [](std::string s0, std::string const& s1) { return s0 += " " + s1; });
}
}  // namespace bionicpro::openid
