#include <adbxx/adbxx_encoding.hpp>

#include <charconv>

namespace AdbXx {
uint32_t le_decode(std::array<char, 4> data) {
  const auto sv = std::string_view(data.data(), 4);
  uint32_t result;
  std::from_chars(sv.data(), sv.data() + sv.size(), result, 16);
  return result;
}
} // namespace AdbXx
