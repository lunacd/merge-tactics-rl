#ifndef included_scrcpyxx_hpp
#define included_scrcpyxx_hpp

#include <adbxx/adbxx_ltv.hpp>

#include <expected>
#include <filesystem>

#include <boost/asio/awaitable.hpp>

namespace AdbXx {
class AdbXx {
public:
  class Device {
  public:
    explicit Device(const std::string &name, const std::string &state)
        : m_name(name), m_state(state) {}
    Device &operator=(const Device &rhs) {
      m_name = rhs.m_name;
      m_state = rhs.m_state;
      return *this;
    }
    Device(const Device &rhs) : m_name{rhs.m_name}, m_state{rhs.m_state} {}

  private:
    friend class AdbXx;

    std::string m_name;
    std::string m_state;
  };

  AdbXx()
      : m_ltv_client(boost::asio::ip::tcp::endpoint(
            boost::asio::ip::make_address("127.0.0.1"), 5037)) {};

  boost::asio::awaitable<std::vector<Device>> list_devices();

  std::expected<void, std::string> select_device(const Device &device);

  boost::asio::awaitable<void> push(const std::filesystem::path &source_path,
                                    const std::filesystem::path &dest_path,
                                    std::filesystem::perms perms);

private:
  LtvClient m_ltv_client;
  boost::asio::io_context m_io_context;
  std::optional<Device> m_selected_device;

  // There is no string_view constructor for std::runtime_error
  static constexpr char const *k_response_format_error =
      "Failed to parse ADB response.";

  static std::vector<Device> parse_host_device_response(const std::string &res);
  boost::asio::awaitable<void> select_host_transport();
};
} // namespace AdbXx

#endif // included_scrcpyxx_hpp
