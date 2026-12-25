#include <scrcpyxx/scrcpyxx_ltv.hpp>

#include <format>
#include <iostream>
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

namespace ScrcpyXx {
asio::awaitable<std::string> LtvClient::send(const std::string &message,
                                             asio::io_context &io_context) {
  asio::ip::tcp::socket socket{io_context};
  co_await socket.async_connect(m_endpoint);

  const std::string header = std::format("{:0>4x}", message.size());

  std::cout << "Sending header: " << header << std::endl;
  co_await asio::async_write(socket, asio::buffer(header));
  std::cout << "Sending message: " << message << std::endl;
  co_await asio::async_write(socket, asio::buffer(message));

  {
    std::array<char, 4> response_header;

    auto [ec, bytes_read] =
        co_await asio::async_read(socket, asio::buffer(response_header),
                                  asio::as_tuple(asio::use_awaitable));

    if (ec || bytes_read != 4) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
    if (std::string_view(response_header.data(), 4) != "OKAY") {
      throw std::runtime_error("Unexpected response header");
    }
  }

  size_t response_length = 0;
  {
    std::array<char, 4> response_length_buffer;
    auto [ec, bytes_read] =
        co_await asio::async_read(socket, asio::buffer(response_length_buffer),
                                  asio::as_tuple(asio::use_awaitable));
    if (ec || bytes_read != 4) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
    response_length =
        std::stoul(std::string(response_length_buffer.data(), 4), nullptr, 16);

    std::cout << "Response length: " << response_length << std::endl;
  }

  {
    std::vector<char> response_buffer(response_length);
    auto [ec, bytes_read] =
        co_await asio::async_read(socket, asio::buffer(response_buffer),
                                  asio::as_tuple(asio::use_awaitable));
    if ((ec && ec != asio::error::eof) || bytes_read != response_length) {
      throw boost::system::system_error(ec ? ec
                                           : asio::error::operation_aborted);
    }
    co_return std::string(response_buffer.data(), bytes_read);
  }
}
} // namespace ScrcpyXx