#include <adbxx/adbxx_encoding.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

namespace AdbXx {
namespace {

template <typename... Bytes>
constexpr std::array<std::byte, sizeof...(Bytes)> make_bytes(Bytes... b) {
  return {static_cast<std::byte>(b)...};
}

TEST(AdbXxEncodingTest, LeEncodeZero) {
  EXPECT_EQ(le_encode<uint8_t>(0), make_bytes(0x00));
  EXPECT_EQ(le_encode<uint16_t>(0), make_bytes(0x00, 0x00));
  EXPECT_EQ(le_encode<uint32_t>(0), make_bytes(0x00, 0x00, 0x00, 0x00));
  EXPECT_EQ(le_encode<uint64_t>(0),
            make_bytes(0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00));
}

TEST(AdbXxEncodingTest, LeEncodeByteOrder) {
  EXPECT_EQ(le_encode<uint16_t>(0x1234), make_bytes(0x34, 0x12));
  EXPECT_EQ(le_encode<uint32_t>(0x12345678),
            make_bytes(0x78, 0x56, 0x34, 0x12));
  EXPECT_EQ(le_encode<uint64_t>(0x0102030405060708ULL),
            make_bytes(0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01));
}

TEST(AdbXxEncodingTest, LeDecodeZero) {
  EXPECT_EQ(le_decode<uint8_t>(make_bytes(0x00)), 0u);
  EXPECT_EQ(le_decode<uint16_t>(make_bytes(0x00, 0x00)), 0u);
  EXPECT_EQ(le_decode<uint32_t>(make_bytes(0x00, 0x00, 0x00, 0x00)), 0u);
  EXPECT_EQ(le_decode<uint64_t>(
                make_bytes(0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)),
            0ULL);
}

TEST(AdbXxEncodingTest, LeDecodeByteOrder) {
  EXPECT_EQ(le_decode<uint16_t>(make_bytes(0x34, 0x12)), 0x1234u);
  EXPECT_EQ(le_decode<uint32_t>(make_bytes(0x78, 0x56, 0x34, 0x12)),
            0x12345678u);
  EXPECT_EQ(le_decode<uint64_t>(
                make_bytes(0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01)),
            0x0102030405060708ULL);
}

TEST(AdbXxEncodingTest, LeRoundTrip) {
  for (uint32_t val : {0u, 1u, 13u, 65536u, 0xDEADBEEFu, 0xFFFFFFFFu}) {
    EXPECT_EQ(le_decode<uint32_t>(le_encode<uint32_t>(val)), val);
  }
}

TEST(AdbXxEncodingTest, HexEncodeFourDigits) {
  EXPECT_EQ(hex_encode<4>(0u), "0000");
  EXPECT_EQ(hex_encode<4>(12u), "000c");
  EXPECT_EQ(hex_encode<4>(0x00ffu), "00ff");
  EXPECT_EQ(hex_encode<4>(0x1a2bu), "1a2b");
  EXPECT_EQ(hex_encode<4>(0xffffu), "ffff");
}

TEST(AdbXxEncodingTest, HexDecodeValid) {
  EXPECT_EQ(hex_decode({'0', '0', '0', '0'}), 0x0000u);
  EXPECT_EQ(hex_decode({'0', '0', '0', 'c'}), 0x000cu);
  EXPECT_EQ(hex_decode({'0', '0', 'F', 'F'}), 0x00FFu);
  EXPECT_EQ(hex_decode({'a', 'B', '1', '2'}), 0xAB12u);
  EXPECT_EQ(hex_decode({'f', 'f', 'f', 'f'}), 0xFFFFu);
}

TEST(AdbXxEncodingTest, HexDecodeInvalidThrows) {
  EXPECT_THROW(hex_decode({'z', 'z', 'z', 'z'}), std::runtime_error);
  EXPECT_THROW(hex_decode({'1', '2', 'z', 'z'}), std::runtime_error);
  EXPECT_THROW(hex_decode({' ', '0', '0', '1'}), std::runtime_error);
  EXPECT_THROW(hex_decode({'-', '0', '0', '1'}), std::runtime_error);
  EXPECT_THROW(hex_decode({'0', 'x', '0', '1'}), std::runtime_error);
  EXPECT_THROW(hex_decode({'0', '0', '0', ' '}), std::runtime_error);
}

} // namespace
} // namespace AdbXx
