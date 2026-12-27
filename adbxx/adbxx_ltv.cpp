#include <adbxx/adbxx_ltv.hpp>

#include <chrono>
#include <format>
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

asio::awaitable<void> LtvClient::send_data(
    asio::stream_file &data,
    const std::chrono::time_point<std::chrono::file_clock> &mtime) {
  if (!m_socket.has_value()) {
    throw std::runtime_error("Connection is not initialized");
  }

  constexpr int max_chunk_size = 65536 - 1;
  std::array<std::byte, max_chunk_size> buffer;

  while (true) {
    // Read at most max_chunk_size from data file
    const auto [ec, bytes_read] = co_await asio::async_read(
        data, asio::buffer(buffer), asio::as_tuple(asio::use_awaitable));
    if (ec && ec != asio::error::eof) {
      throw boost::system::system_error(ec);
    }

    co_await send_packet("DATA", std::span(buffer.data(), bytes_read));

    // We read the entire file, finish
    if (ec == asio::error::eof) {
      break;
    }
  }

  co_return;
}

template <std::ranges::input_range T>
  requires(sizeof(std::ranges::range_value_t<T>) == 1)
asio::awaitable<void>
LtvClient::send_packet(const std::optional<std::string> &header,
                       const T &data) {
  if (!m_socket.has_value()) {
    throw std::runtime_error("Connection is not initialized");
  }

  // Write header
  if (header.has_value()) {
    co_await asio::async_write(m_socket.value(), asio::buffer(header.value()));
  }

  if (data.size() == 0) {
    co_return;
  }

  // Write data length
  const std::string data_length = std::format("{:0>4x}", data.size());
  co_await asio::async_write(m_socket.value(), asio::buffer(data_length));

  // Write data
  co_await asio::async_write(m_socket.value(), asio::buffer(data));
}

boost::asio::awaitable<bool> LtvClient::read_response_status() {
  if (!m_socket.has_value()) {
    throw std::runtime_error("Connection is not initialized");
  }

  std::array<char, 4> response_status;

  auto [ec, bytes_read] =
      co_await asio::async_read(m_socket.value(), asio::buffer(response_status),
                                asio::as_tuple(asio::use_awaitable));

  if (ec || bytes_read != 4) {
    throw boost::system::system_error(ec ? ec : asio::error::operation_aborted);
  }
  co_return std::string_view(response_status.data(), 4) == "OKAY";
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
} // namespace AdbXx