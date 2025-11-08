#pragma once
#include <chrono>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include "state_store_config.h"

namespace bionicpro::openid {

class StateStore {
 public:
  explicit StateStore(const StateStoreConfig& config);
  virtual ~StateStore();

  virtual std::string create(std::string_view code_verifier);
  virtual std::string verify(std::string_view state);

 private:
  static std::string create_hash(const std::string& input);
  static std::string generate_random_state();

  void cleanup_expired();
  void cleanup_oldest();

  struct StateEntry {
    std::string code_verifier;
    std::chrono::system_clock::time_point expiry;
    std::string hash;
  };

  std::unordered_map<std::string, StateEntry> store_;
  std::mutex store_mutex_;
  const StateStoreConfig& config_;

  friend class StateStoreTest;
};

}  // namespace bionicpro::openid
