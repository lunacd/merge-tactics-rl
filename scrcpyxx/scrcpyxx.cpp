#include <scrcpyxx/scrcpyxx.hpp>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>

#include <boost/asio/stream_file.hpp>

namespace ScrcpyXx {
namespace fs = std::filesystem;
namespace asio = boost::asio;

boost::asio::awaitable<void>
ScrcpyXx::push(const std::filesystem::path &source_path,
               const std::filesystem::path &dest_path,
               std::filesystem::perms perms) {
  if (!fs::exists(source_path)) {
    throw std::runtime_error("Push source path does not exist.");
  }

  co_await m_ltv_client.initialize_connection(m_io_context);

  // Initiate sync
  co_await m_ltv_client.send_packet(std::nullopt, "sync:");
  auto success = co_await m_ltv_client.read_response_status();
  if (!success) {
    throw std::runtime_error("Failed to initialize sync");
  }

  // Start SEND
  std::string send_header = std::format("{},{}", dest_path.generic_string(),
                                        static_cast<uint32_t>(perms));
  std::cout << "File header" << send_header << "\n";
  co_await m_ltv_client.send_packet("SEND", send_header);

  // Send data
  asio::stream_file source_file(m_io_context);
  boost::system::error_code ec;
  source_file.open(source_path.generic_string(), asio::stream_file::read_only,
                   ec);
  co_await m_ltv_client.send_data(source_file,
                                  fs::last_write_time(source_path));

  // Check status
  success = co_await m_ltv_client.read_response_status();
  if (!success) {
    throw std::runtime_error("Failed to initialize sync");
  }

  // Quit
  co_await m_ltv_client.send_packet("QUIT", std::array<char, 0>{});

  co_return;
}
} // namespace ScrcpyXx