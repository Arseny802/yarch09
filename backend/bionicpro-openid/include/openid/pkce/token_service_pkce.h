#pragma once
#include <memory>
#include <string>
#include <string_view>

#include "../jwtoken.h"
#include "../token_service.h"
#include "state_store_config.h"

namespace bionicpro::openid {

class TokenServicePKCE : public TokenService {
 public:
  TokenServicePKCE(const Config& config);
  ~TokenServicePKCE();

  std::string create_authorization_url() const override;
  JWToken handle_callback(std::string_view code, std::string_view state);

 private:
  struct PkcePair {
    std::string code_verifier;
    std::string code_challenge;
  };

  PkcePair generate_pkce_pair() const;
  JWToken exchange_code(std::string_view code, std::string_view code_verifier,
                        std::string_view client_id);

  std::unique_ptr<class StateStore> state_store_;

  friend class TokenServicePKCETest;
};

}  // namespace bionicpro::openid
