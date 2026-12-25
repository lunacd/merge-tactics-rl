#ifndef included_scrcpyxx_hpp
#define included_scrcpyxx_hpp

#include <scrcpyxx/scrcpyxx_ltv.hpp>

#include <filesystem>

#include <boost/asio/awaitable.hpp>

namespace ScrcpyXx {
class ScrcpyXx {
public:
  ScrcpyXx()
      : m_ltv_client(boost::asio::ip::tcp::endpoint(
            boost::asio::ip::make_address("127.0.0.1"), 5037)) {};

  boost::asio::awaitable<void> push(const std::filesystem::path &source_path,
                                    const std::filesystem::path &dest_path,
                                    std::filesystem::perms perms);

private:
  LtvClient m_ltv_client;
  boost::asio::io_context m_io_context;
};
} // namespace ScrcpyXx

#endif // included_scrcpyxx_hpp
