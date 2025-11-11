#pragma once
#include <chrono>

namespace bionicpro::openid {

struct StateStoreConfig {
  std::chrono::milliseconds expiry_duration{std::chrono::seconds(300)};
  bool enable_cryptographic_verification{true};
  size_t max_entries{1000};
};

}  // namespace bionicpro::openid
