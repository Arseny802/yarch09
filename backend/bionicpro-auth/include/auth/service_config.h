#pragma once
#include <fmt/format.h>

#include <memory>
#include <string>
#include <string_view>

#include "openid/config.h"

namespace bionicpro::auth {

struct ServiceConfig : openid::Config {
  bool debug = false;
  const int concurrency = 4;

  ServiceConfig() noexcept {
    port = 8082;
  }
};

}  // namespace bionicpro::auth
