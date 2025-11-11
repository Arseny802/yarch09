#include "openid/utils.h"

#include <picosha2.h>

#include <iomanip>
#include <random>
#include <sstream>
#include <string>
#include <string_view>

namespace bionicpro::openid {

namespace {
constexpr bool should_encode(unsigned char c) {
  return !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' ||
           c == '_' || c == '.' || c == '~');
}
}  // namespace

std::string url_encode(const std::string_view value) {
  std::ostringstream escaped;
  escaped.fill('0');
  escaped << std::hex;

  for (unsigned char c : value) {
    if (should_encode(c)) {
      escaped << '%' << std::setw(2) << int(c);
    } else {
      escaped << c;
    }
  }

  return escaped.str();
}

std::string url_decode(const std::string_view value) {
  std::string result;
  result.reserve(value.length());

  for (std::size_t i = 0; i < value.length(); ++i) {
    if (value[i] == '%' && i + 2 < value.length()) {
      int ch;
      std::istringstream hex_stream(std::string{value[i + 1], value[i + 2]});
      if (hex_stream >> std::hex >> ch) {
        result += static_cast<char>(ch);
        i += 2;
        continue;
      }
    }
    result += value[i];
  }

  return result;
}

std::string base64url_encode(const std::string& input) {
  static const std::string base64_chars =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

  std::string ret;
  unsigned int i = 0;
  unsigned int j = 0;
  unsigned char char_array_3[3];
  unsigned char char_array_4[4];

  const unsigned char* bytes_to_encode = reinterpret_cast<const unsigned char*>(input.c_str());
  unsigned int in_len = input.length();

  while (in_len--) {
    char_array_3[i++] = *(bytes_to_encode++);
    if (i == 3) {
      char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
      char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
      char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
      char_array_4[3] = char_array_3[2] & 0x3f;

      for (i = 0; i < 4; i++)
        ret += base64_chars[char_array_4[i]];
      i = 0;
    }
  }

  if (i) {
    for (j = i; j < 3; j++)
      char_array_3[j] = '\0';

    char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
    char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
    char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);

    for (j = 0; j < i + 1; j++)
      ret += base64_chars[char_array_4[j]];
  }

  return ret;  // Base64URL doesn't use padding
}

std::string generate_random_string(std::size_t length) {
  static constexpr std::string_view charset =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";

  std::random_device rd;
  std::mt19937_64 gen(rd());  // 64-bit Mersenne Twister
  std::uniform_int_distribution<size_t> dist(0, charset.size() - 1);

  std::string result;
  result.reserve(length);
  std::generate_n(std::back_inserter(result), length, [&] { return charset[dist(gen)]; });
  return result;
}

}  // namespace bionicpro::openid
