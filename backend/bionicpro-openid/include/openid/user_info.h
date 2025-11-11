#pragma once
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace bionicpro::openid {

struct UserInfo {
  std::string sub;
  std::string name;
  std::string given_name;
  std::string family_name;
  std::string preferred_username;
  std::string email;
  std::string picture;  // link

  NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(UserInfo, sub, name, given_name, family_name,
                                              preferred_username, email, picture);

  std::string error{};
  std::string error_description{};

  inline bool is_success() const {
    return error.empty() && error_description.empty();
  }
};

}  // namespace bionicpro::openid
