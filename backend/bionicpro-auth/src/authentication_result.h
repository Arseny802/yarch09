#pragma once
#include <fmt/format.h>

#include <nlohmann/json.hpp>
#include <string>

namespace bionicpro::auth {

struct AuthentificationResult {
  bool isAuthenticated;
  std::string service = "bionicpro_auth";
  std::string error{};
  std::string details{};

  NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(AuthentificationResult, isAuthenticated, service,
                                              error, details)
};

}  // namespace bionicpro::auth
