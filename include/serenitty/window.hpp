#ifndef SERENITTY_WINDOW_HPP
#define SERENITTY_WINDOW_HPP

#include <cstddef>

namespace serenitty
{
class Window
{
public:
    Window(std::size_t rows = 24, std::size_t cols = 80) noexcept;
    ~Window() noexcept;

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    void run(int ptyMasterFd);

    void postInput(const char *data, std::size_t len) noexcept;

private:
    struct Impl;
    Impl *m_impl{nullptr};
};

}

#endif
