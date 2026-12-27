#ifndef included_adbxx_ltv_hpp
#define included_adbxx_ltv_hpp

#include <boost/asio/awaitable.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/stream_file.hpp>

#include <chrono>
#include <optional>
#include <ranges>
#include <string>

namespace AdbXx {
class LtvClient {
public:
  LtvClient(boost::asio::ip::tcp::endpoint &&endpoint)
      : m_endpoint(std::move(endpoint)) {};

  boost::asio::awaitable<void> initialize_connection();

  boost::asio::awaitable<void>
  send_data(boost::asio::stream_file &data,
            const std::chrono::time_point<std::chrono::file_clock> &mtime);

  template <std::ranges::input_range T>
    requires(sizeof(std::ranges::range_value_t<T>) == 1)
  boost::asio::awaitable<void>
  send_packet(const std::optional<std::string> &header, const T &data);

  boost::asio::awaitable<bool> read_response_status();

  boost::asio::awaitable<std::string> read_response_content();

private:
  boost::asio::ip::tcp::endpoint m_endpoint;
  std::optional<boost::asio::ip::tcp::socket> m_socket;
};
} // namespace AdbXx

#endif // included_scrcpyxx_ltv_hpp
