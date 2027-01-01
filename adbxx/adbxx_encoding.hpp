#ifndef included_adbxx_encoding_hpp
#define included_adbxx_encoding_hpp

#include <array>
#include <concepts>
#include <cstdint>
#include <format>
#include <string>
#include <type_traits>

namespace AdbXx {
template <std::integral T> std::array<std::byte, sizeof(T)> le_encode(T val) {
  // Cast to unsigned
  using Unsigned = std::make_unsigned_t<T>;
  auto unsigned_val = static_cast<Unsigned>(val);
  std::array<std::byte, sizeof(T)> result;

  for (size_t i = 0; i < sizeof(T); ++i) {
    // Extract the least significant byte
    result[i] = static_cast<std::byte>((unsigned_val >> (i * 8)) & 0xFF);
  }
  return result;
}

template <std::unsigned_integral T>
T le_decode(const std::array<std::byte, sizeof(T)> &bytes) {
  T result = 0;
  for (size_t i = 0; i < sizeof(T); ++i) {
    result += static_cast<T>(bytes[i]) << (i * 8);
  }
  return result;
}

template <unsigned int n, std::integral T> std::string hex_encode(T val) {
  return std::format("{:0>{}x}", val, n);
}

uint32_t hex_decode(std::array<char, 4> data);
} // namespace AdbXx

#endif
