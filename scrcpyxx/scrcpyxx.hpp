#ifndef included_scrcpyxx_hpp
#define included_scrcpyxx_hpp

#include <boost/asio/awaitable.hpp>

namespace ScrcpyXx {
class ScrcpyXx {
public:
  boost::asio::awaitable<void> initialize_server();
};
} // namespace ScrcpyXx

#endif