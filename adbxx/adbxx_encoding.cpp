#include <adbxx/adbxx_encoding.hpp>

#include <charconv>
#include <stdexcept>

namespace AdbXx {
uint32_t hex_decode(std::array<char, 4> data) {
  const auto sv = std::string_view(data.data(), 4);
  uint32_t result = 0;
  const auto chars_result =
      std::from_chars(sv.data(), sv.data() + sv.size(), result, 16);
  if (chars_result.ec != std::errc{} ||
      chars_result.ptr != sv.data() + sv.size()) {
    throw std::runtime_error("Failed to parse hex value");
  }
  return result;
}
} // namespace AdbXx
