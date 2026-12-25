#ifndef included_scrcpyxx_promise_hpp
#define included_scrcpyxx_promise_hpp

#include <coroutine>
#include <exception>
#include <functional>

namespace ScrcpyXx {
template <typename T> class Promise;

template <typename T> class Awaiter {
public:
  Awaiter(Promise<T> &promise) : m_promise(promise) {}

  bool await_ready() const noexcept;

  void await_suspend(std::coroutine_handle<> handle);

  void await_resume() const noexcept {}

private:
  Promise<T> &m_promise;
};

template <typename T> class Promise {
public:
  Promise() = default;

  bool is_ready() const { return m_is_ready; }

  void add_callback(std::function<void()> callback) {
    m_callback = std::move(callback);
  }

  void set_result(T value) {
    if (m_is_ready) {
      return;
    }
    m_result = std::move(value);
    m_is_ready = true;
    m_callback();
  };

  Awaiter<T> operator co_await() { return Awaiter<T>(*this); }

private:
  bool m_is_ready = false;
  std::function<void()> m_callback;
  T m_result;
};

template <typename T> bool Awaiter<T>::await_ready() const noexcept {
  return m_promise.is_ready();
}

template <typename T>
void Awaiter<T>::await_suspend(std::coroutine_handle<> handle) {
  m_promise.add_callback([handle]() { handle.resume(); });
}
} // namespace ScrcpyXx

template <typename T, typename... Args>
class std::coroutine_traits<ScrcpyXx::Promise<T>, Args...> {
public:
  class promise_type {
  public:
    ScrcpyXx::Promise<T> promise;
    ScrcpyXx::Promise<T> get_return_object() { return promise; }

    std::suspend_never initial_suspend() noexcept { return {}; };
    std::suspend_never final_suspend() noexcept { return {}; };

    void return_value(T value) { promise.set_result(value); }

    void unhandled_exception() {
      std::rethrow_exception(std::current_exception());
    };
  };
};

#endif // included_scrcpyxx_promise_hpp
