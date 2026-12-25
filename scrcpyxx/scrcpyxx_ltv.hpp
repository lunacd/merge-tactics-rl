#ifndef included_scrcpyxx_ltv_hpp
#define included_scrcpyxx_ltv_hpp

#include <boost/asio/awaitable.hpp>
#include <boost/asio/ip/tcp.hpp>

#include <string>

namespace ScrcpyXx {
class LtvClient {
public:
  LtvClient(boost::asio::ip::tcp::endpoint &&endpoint)
      : m_endpoint(std::move(endpoint)) {};
  boost::asio::awaitable<std::string> send(const std::string &message,
                                           boost::asio::io_context &io_context);

private:
  boost::asio::ip::tcp::endpoint m_endpoint;
};
} // namespace ScrcpyXx

#endif // included_scrcpyxx_ltv_hpp
