#pragma once
#include <fmt/format.h>

#include <memory>
#include <set>
#include <string>

#include "kafka_config.h"
#include "minio_config.h"
#include "openid/config.h"

namespace bionicpro::reports {

struct ServiceConfig : openid::Config {
  bool debug = true;
  const int concurrency = 4;

  ServiceConfig() noexcept {
    port = 8083;
  }

  MinioConfig minio_config;
  KafkaConfig kafka_config;
};

}  // namespace bionicpro::reports
