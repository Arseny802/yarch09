#pragma once
#include <fmt/format.h>

#include <string>

namespace bionicpro::reports {

struct MinioConfig {
  std::string host = "minio";
  int port = 9000;

  std::string access_key = "minio_user";
  std::string secret_key = "minio_password";
  std::string bucket = "reports";
  bool use_ssl = false;

  std::string get_endpoint() const {
    return fmt::format("{}:{}", host, port);
  }
};

}  // namespace bionicpro::reports
