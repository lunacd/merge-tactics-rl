#include <adbxx/adbxx.hpp>

#include <chrono>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>

#include <boost/asio/stream_file.hpp>

namespace AdbXx {
namespace fs = std::filesystem;
namespace asio = boost::asio;

asio::awaitable<std::vector<AdbXx::Device>> AdbXx::list_devices() {
  co_await m_ltv_client.initialize_connection();
  co_await m_ltv_client.send_request("host:devices");
  const auto result = co_await m_ltv_client.read_response_status();
  if (!result) {
    throw std::runtime_error("Failed to query connected devices: " +
                             result.error());
  }
  const auto res = co_await m_ltv_client.read_response_content();
  co_return parse_host_device_response(res);
}

std::expected<void, std::string> AdbXx::select_device(const Device &device) {
  if (device.m_state != "device") {
    return std::unexpected("The given device is not ready.");
  }
  m_selected_device = device;
  return {};
}

asio::awaitable<void> AdbXx::push(const std::filesystem::path &source_path,
                                  const std::filesystem::path &dest_path,
                                  std::filesystem::perms perms) {
  if (!fs::exists(source_path)) {
    throw std::runtime_error("Push source path does not exist.");
  }

  co_await select_host_transport();

  co_await m_ltv_client.initialize_connection();

  // Initiate sync
  co_await m_ltv_client.send_request("sync:");
  auto result = co_await m_ltv_client.read_response_status();
  if (!result) {
    throw std::runtime_error("Failed to initialize sync: " + result.error());
  }

  // Start SEND
  std::string send_header = std::format("{},{}", dest_path.generic_string(),
                                        static_cast<uint32_t>(perms));
  std::cout << "File header" << send_header << "\n";
  co_await m_ltv_client.send_sync_packet(
      "SEND", static_cast<uint32_t>(send_header.size()), send_header);

  // Send data
  asio::stream_file file_stream(m_io_context);
  boost::system::error_code ec;
  file_stream.open(source_path.generic_string(), asio::stream_file::read_only,
                   ec);
  co_await m_ltv_client.send_sync_packet("DATA", file_stream);
  const auto mtime = std::chrono::clock_cast<std::chrono::system_clock>(
      fs::last_write_time(source_path));
  const auto mtime_epoch =
      std::chrono::duration_cast<std::chrono::seconds>(mtime.time_since_epoch())
          .count();
  co_await m_ltv_client.send_sync_packet(
      "DONE", static_cast<uint32_t>(mtime_epoch), std::array<std::byte, 0>{});

  // Check status
  result = co_await m_ltv_client.read_sync_response_status();
  if (!result) {
    throw std::runtime_error("Failed to initialize sync");
  }

  // Quit
  co_await m_ltv_client.send_sync_packet("QUIT", std::nullopt,
                                         std::array<char, 0>{});

  co_return;
}

std::vector<AdbXx::Device>
AdbXx::parse_host_device_response(const std::string &res) {
  // Response format:
  // *( <devise name> \t <state> \n )
  std::vector<AdbXx::Device> result;
  size_t index = 0;
  while (index < res.length()) {
    // Device name
    const auto tab_index = res.find_first_of('\t', index);
    if (tab_index == std::string::npos) {
      throw std::runtime_error(k_response_format_error);
    }
    const auto device_name = res.substr(index, tab_index - index);
    index = tab_index + 1;

    // State
    const auto line_feed_index = res.find_first_of('\n', index);
    if (line_feed_index == std::string::npos) {
      throw std::runtime_error(k_response_format_error);
    }
    const auto state = res.substr(index, line_feed_index - index);
    result.emplace_back(device_name, state);
    index = line_feed_index + 1;
  }
  return result;
}

boost::asio::awaitable<void> AdbXx::select_host_transport() {
  if (!m_selected_device) {
    throw std::runtime_error("Push needs a device selected.");
  }

  co_await m_ltv_client.initialize_connection();

  co_await m_ltv_client.send_request(
      std::format("host:transport:{}", m_selected_device->m_name));

  const auto result = co_await m_ltv_client.read_response_status();
  if (!result) {
    throw std::runtime_error("Failed selecting device: " + result.error());
  }
}
} // namespace AdbXx
