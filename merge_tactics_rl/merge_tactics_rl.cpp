#include <adbxx/adbxx.hpp>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

int main() {
  boost::asio::io_context io_context;

  // ScrcpyXx::LtvClient client(boost::asio::ip::tcp::endpoint(
  //     boost::asio::ip::make_address("127.0.0.1"), 5037));

  // std::string msg = "host:devices";
  // boost::asio::co_spawn(io_context, client.send_request(msg, io_context),
  //                       [](std::exception_ptr ep, std::string result) {
  //                         if (ep) {
  //                           try {
  //                             std::rethrow_exception(ep);
  //                           } catch (const std::exception &e) {
  //                             std::cerr << "Error: " << e.what() << "\n";
  //                           }
  //                         } else {
  //                           std::cout << "Received response: " << result
  //                                     << std::endl;
  //                         }
  //                       });

  io_context.run();
  return 0;
}
