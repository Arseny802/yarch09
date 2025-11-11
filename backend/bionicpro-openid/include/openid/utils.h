#pragma once
#include <string>
#include <string_view>

namespace bionicpro::openid {

std::string url_encode(const std::string_view value);
std::string url_decode(const std::string_view value);
std::string base64url_encode(const std::string& input);
std::string generate_random_string(std::size_t length);

}  // namespace bionicpro::openid
