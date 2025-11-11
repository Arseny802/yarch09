#include "openid/utils.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <string_view>

namespace bionicpro::openid {
namespace {

using ::testing::HasSubstr;
using ::testing::Not;

// Тесты для url_encode

TEST(URLEncodeTest, EmptyString) {
  EXPECT_EQ(url_encode(""), "");
}

TEST(URLEncodeTest, Alphanumeric) {
  EXPECT_EQ(url_encode("abc123"), "abc123");
}

TEST(URLEncodeTest, SafeChars) {
  EXPECT_EQ(url_encode("abc-._~"), "abc-._~");
}

TEST(URLEncodeTest, UnsafeChars) {
  EXPECT_EQ(url_encode("hello world!@#"), "hello%20world%21%40%23");
  EXPECT_EQ(url_encode("a b+c"), "a%20b%2bc");
}

TEST(URLEncodeTest, PercentEncoding) {
  EXPECT_EQ(url_encode("%"), "%25");
}

TEST(URLEncodeTest, NonASCII) {
  // Пример с символом за пределами ASCII (например, UTF-8 'ñ' = 0xC3 0xB1)
  std::string non_ascii = "\xC3\xB1";  // 'ñ' в UTF-8
  EXPECT_EQ(url_encode(non_ascii), "%c3%b1");
}

// Тесты для url_decode

TEST(URLDecodeTest, EmptyString) {
  EXPECT_EQ(url_decode(""), "");
}

TEST(URLDecodeTest, NoEncoding) {
  EXPECT_EQ(url_decode("abc123"), "abc123");
}

TEST(URLDecodeTest, DecodesPercent) {
  EXPECT_EQ(url_decode("hello%20world"), "hello world");
  EXPECT_EQ(url_decode("a%21b%40c"), "a!b@c");
}

TEST(URLDecodeTest, IgnoresInvalidHex) {
  EXPECT_EQ(url_decode("%2"), "%2");      // Недостаточно символов
  EXPECT_EQ(url_decode("%GG"), "%GG");    // Недопустимые hex цифры
  EXPECT_EQ(url_decode("%%20%"), "% %");  // Частичное
}

TEST(URLDecodeTest, MixedValidInvalid) {
  EXPECT_EQ(url_decode("a%20b%GGc"), "a b%GGc");
}

TEST(URLDecodeTest, NonASCIIHex) {
  EXPECT_EQ(url_decode("%c3%b1"), "\xC3\xB1");  // Должно декодировать 'ñ'
}

TEST(URLDecodeTest, CaseInsensitiveHex) {
  EXPECT_EQ(url_decode("%c3%B1"), "\xC3\xB1");
  EXPECT_EQ(url_decode("%C3%b1"), "\xC3\xB1");
}

// Тесты обратимости: url_decode(url_encode(x)) == x

TEST(URLEncodeDecodeTest, RoundtripAlphanumeric) {
  std::string input = "abc123";
  EXPECT_EQ(url_decode(url_encode(input)), input);
}

TEST(URLEncodeDecodeTest, RoundtripSpecialChars) {
  std::string input = "hello world!@#$%^&*()_+{}[]:;<>,./?";
  EXPECT_EQ(url_decode(url_encode(input)), input);
}

TEST(URLEncodeDecodeTest, RoundtripNonASCII) {
  std::string input = "café naïve 100%";  // содержит 'é', 'ï', '%'
  EXPECT_EQ(url_decode(url_encode(input)), input);
}

TEST(URLEncodeDecodeTest, RoundtripEmpty) {
  std::string input = "";
  EXPECT_EQ(url_decode(url_encode(input)), input);
}

// Тесты для base64url_encode

TEST(Base64URLEncodeTest, EmptyString) {
  EXPECT_EQ(base64url_encode(""), "");
}

TEST(Base64URLEncodeTest, SingleByte) {
  EXPECT_EQ(base64url_encode("A"), "QQ");
}

TEST(Base64URLEncodeTest, TwoBytes) {
  EXPECT_EQ(base64url_encode("AB"), "QUI");
}

TEST(Base64URLEncodeTest, ThreeBytes) {
  EXPECT_EQ(base64url_encode("ABC"), "QUJD");
}

TEST(Base64URLEncodeTest, FourBytes) {
  EXPECT_EQ(base64url_encode("ABCD"), "QUJDRA");
}

TEST(Base64URLEncodeTest, RFCExample) {
  EXPECT_EQ(base64url_encode("Hello, World!"), "SGVsbG8sIFdvcmxkIQ");
}

TEST(Base64URLEncodeTest, NoPadding) {
  // Base64URL не использует '='
  EXPECT_THAT(base64url_encode("A"), Not(HasSubstr("=")));
  EXPECT_THAT(base64url_encode("AB"), Not(HasSubstr("=")));
}

// Тесты для generate_random_string

TEST(GenerateRandomStringTest, CorrectLength) {
  for (int len = 0; len < 100; ++len) {
    EXPECT_EQ(generate_random_string(len).size(), len);
  }
}

TEST(GenerateRandomStringTest, EmptyString) {
  EXPECT_EQ(generate_random_string(0), "");
}

TEST(GenerateRandomStringTest, ContainsOnlyCharsetChars) {
  std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
  std::string result = generate_random_string(1000);

  for (char c : result) {
    EXPECT_TRUE(charset.find(c) != std::string::npos) << "Invalid char: " << c;
  }
}

TEST(GenerateRandomStringTest, NotDeterministic) {
  std::string s1 = generate_random_string(32);
  std::string s2 = generate_random_string(32);
  // Возможно, совпадут, но крайне маловероятно
  EXPECT_NE(s1, s2) << "Слишком высок риск совпадения, но если падает — проверить seed.";
}

}  // namespace
}  // namespace bionicpro::openid
