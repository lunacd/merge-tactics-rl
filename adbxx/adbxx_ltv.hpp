#ifndef included_adbxx_ltv_hpp
#define included_adbxx_ltv_hpp

#include <adbxx/adbxx_encoding.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/stream_file.hpp>
#include <boost/asio/write.hpp>

#include <cstdint>
#include <expected>
#include <optional>
#include <ranges>
#include <string>

namespace AdbXx {
class LtvClient {
public:
  LtvClient(boost::asio::ip::tcp::endpoint &&endpoint)
      : m_endpoint(std::move(endpoint)) {};

  boost::asio::awaitable<void> initialize_connection();

  boost::asio::awaitable<void> send_request(const std::string &request);

  template <std::ranges::input_range T>
    requires(sizeof(std::ranges::range_value_t<T>) == 1)
  boost::asio::awaitable<void>
  send_sync_packet(const std::optional<std::string> &header,
                   std::optional<std::uint32_t> length, const T &data) {
    ensure_init();

    // Write header
    if (header.has_value()) {
      co_await boost::asio::async_write(m_socket.value(),
                                        boost::asio::buffer(header.value()));
    }

    // Write length
    // This field might be used as mtime in DONE packets
    if (length) {
      co_await boost::asio::async_write(
          m_socket.value(), boost::asio::buffer(le_encode(length.value())));
    }

    // Write data
    if (data.size() != 0) {
      co_await boost::asio::async_write(m_socket.value(),
                                        boost::asio::buffer(data));
    }
  }

  boost::asio::awaitable<void>
  send_sync_packet(const std::optional<std::string> header,
                   boost::asio::stream_file &stream);

  boost::asio::awaitable<std::expected<void, std::string>>
  read_response_status();

  boost::asio::awaitable<std::expected<void, std::string>>
  read_sync_response_status();

  boost::asio::awaitable<std::string> read_response_content();

private:
  void ensure_init() const;

  boost::asio::ip::tcp::endpoint m_endpoint;
  std::optional<boost::asio::ip::tcp::socket> m_socket;
};
} // namespace AdbXx

#endif // included_scrcpyxx_ltv_hpp
