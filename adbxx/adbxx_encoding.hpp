#ifndef included_adbxx_encoding_hpp
#define included_adbxx_encoding_hpp

#include <array>
#include <concepts>
#include <format>
#include <string>
#include <type_traits>


namespace AdbXx {
template <std::integral T> std::array<std::byte, sizeof(T)> le_encode(T val) {
  // Cast to unsigned
  using Unsigned = std::make_unsigned_t<T>;
  const auto unsighed_val = static_cast<Unsigned>(val);
  std::array<std::byte, sizeof(T)> result;

  for (std::size_t i = 0; i < sizeof(T); ++i) {
    // Extract the least significant byte
    result[i] = static_cast<std::byte>((result >> (i * 8)) & 0xFF);
  }
  return result;
}

template <unsigned int n, std::integral T> std::string hex_encode(T val) {
  const std::string data_length = std::format("{:0>{}x}", val.size(), n);
}
} // namespace AdbXx

#endif
