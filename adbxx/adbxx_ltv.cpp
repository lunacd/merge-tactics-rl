#include <adbxx/adbxx_encoding.hpp>
#include <adbxx/adbxx_ltv.hpp>

#include <cstdint>
#include <expected>
#include <limits>
#include <stdexcept>
#include <utility>

#include <boost/asio/as_tuple.hpp>
#include <boost/asio/basic_socket.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>
#include <boost/system/error_code.hpp>

namespace asio = boost::asio;

namespace AdbXx {
asio::awaitable<void> LtvClient::initialize_connection() {
  if (m_socket.has_value() && m_socket->is_open()) {
    co_return;
  }
  auto executor = co_await asio::this_coro::executor;
  asio::ip::tcp::socket socket{executor};
  co_await socket.async_connect(m_endpoint);
  m_socket.emplace(std::move(socket));
}

asio::awaitable<void> LtvClient::send_request(const std::string &request) {
  ensure_init();
  co_await asio::async_write(m_socket.value(),
                             asio::buffer(hex_encode<4>(request.size())));
  co_await asio::async_write(m_socket.value(), asio::buffer(request));
}

boost::asio::awaitable<void>
LtvClient::send_sync_packet(const std::optional<std::string> header,
                            asio::stream_file &stream) {
  ensure_init();
  const auto file_size = stream.size();
  if (file_size > std::numeric_limits<unsigned int>::max()) {
    throw std::runtime_error(
        "This library does not support pushing files larger than 4GB.");
  }

  co_await asio::async_write(
      m_socket.value(),
      asio::buffer(le_encode(static_cast<uint32_t>(file_size))));

  constexpr unsigned int buffer_size = 65536;
  std::array<std::byte, buffer_size> buffer;
  auto asio_buffer = asio::buffer(buffer);

  while (true) {
    const auto [ec, bytes_read] =
        co_await stream.async_read_some(asio_buffer, asio::as_tuple);

    if (ec && ec != asio::error::eof) {
      throw boost::system::system_error(ec);
    }

    co_await asio::async_write(m_socket.value(), asio_buffer);

    // We read the entire file, finish
    if (ec == asio::error::eof) {
      break;
    }
  }
}

boost::asio::awaitable<std::expected<void, std::string>>
LtvClient::read_response_status() {
  ensure_init();

  std::array<char, 4> response;

  auto [ec, bytes_read] = co_await asio::async_read(
      m_socket.value(), asio::buffer(response), asio::as_tuple);
  if (ec || bytes_read != 4) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }

  if (std::string_view(response.data(), 4) == "OKAY") {
    co_return std::expected<void, std::string>{};
  }

  // FAIL is followed an error message
  std::tie(ec, bytes_read) = co_await asio::async_read(
      m_socket.value(), asio::buffer(response), asio::as_tuple);
  if (ec || bytes_read != 4) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }
  const auto msg_length = hex_decode(response);
  std::string msg(msg_length, ' ');
  std::tie(ec, bytes_read) = co_await asio::async_read(
      m_socket.value(), asio::buffer(msg), asio::as_tuple);
  if (ec || bytes_read != msg_length) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }

  co_return std::unexpected(msg);
}

asio::awaitable<std::expected<void, std::string>>
LtvClient::read_sync_response_status() {
  ensure_init();

  std::string status(4, ' ');
  auto [ec, bytes_read] = co_await asio::async_read(
      m_socket.value(), asio::buffer(status), asio::as_tuple);
  if (ec || bytes_read != 4) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }

  std::array<std::byte, 4> length_buffer;
  std::tie(ec, bytes_read) = co_await asio::async_read(
      m_socket.value(), asio::buffer(length_buffer), asio::as_tuple);
  if (ec || bytes_read != 4) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }
  const auto length = le_decode<uint32_t>(length_buffer);

  std::string msg(length, ' ');
  if (length > 0) {
    std::tie(ec, bytes_read) = co_await asio::async_read(
        m_socket.value(), asio::buffer(msg), asio::as_tuple);
    if (ec || bytes_read != length) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
  }

  if (status != "OKAY") {
    co_return std::unexpected(msg);
  }
  co_return std::expected<void, std::string>{};
}

boost::asio::awaitable<std::string> LtvClient::read_response_content() {
  if (!m_socket.has_value()) {
    throw std::runtime_error("Connection is not initialized");
  }

  size_t response_length = 0;
  {
    std::array<char, 4> response_length_buffer;
    auto [ec, bytes_read] = co_await asio::async_read(
        m_socket.value(), asio::buffer(response_length_buffer),
        asio::as_tuple(asio::use_awaitable));
    if (ec || bytes_read != 4) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
    response_length =
        std::stoul(std::string(response_length_buffer.data(), 4), nullptr, 16);
  }

  {
    std::vector<char> response_buffer(response_length);
    auto [ec, bytes_read] = co_await asio::async_read(
        m_socket.value(), asio::buffer(response_buffer),
        asio::as_tuple(asio::use_awaitable));
    if ((ec && ec != asio::error::eof) || bytes_read != response_length) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
    co_return std::string(response_buffer.data(), bytes_read);
  }
}

void LtvClient::ensure_init() const {
  if (!m_socket.has_value()) {
    throw std::runtime_error("Connection is not initialized");
  }
}
} // namespace AdbXx
