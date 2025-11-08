#pragma once
#include <gmock/gmock.h>

#include "openid/pkce/state_store.h"

class MockStateStore : public bionicpro::openid::StateStore {
 public:
  MockStateStore(const bionicpro::openid::StateStoreConfig& config) : StateStore(config) {
  }
  MOCK_METHOD(std::string, create, (std::string_view code_verifier), (override));
  MOCK_METHOD(std::string, verify, (std::string_view state), (override));
};
