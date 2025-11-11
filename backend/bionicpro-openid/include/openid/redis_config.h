#pragma once
#include <fmt/format.h>

#include <string>

namespace bionicpro::openid {

struct RedisConfig {
  std::string host = "127.0.0.1";
  int port = 6379;

  std::string get_url() const {
    return fmt::format("tcp://{}:{}", host, port);
  }
};

}  // namespace bionicpro::openid
