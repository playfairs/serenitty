#ifndef SERENITTY_SCREEN_HPP
#define SERENITTY_SCREEN_HPP

#include <cstddef>
#include <string>
#include <vector>
#include <cstdint>
#include <deque>

namespace serenitty
{
struct CellAttr
{
    uint8_t fg{7};
    uint8_t bg{0};
    bool fg_is_rgb{false};
    uint32_t fg_rgb{0};
    bool bg_is_rgb{false};
    uint32_t bg_rgb{0};
    bool bold{false};
    bool inverse{false};
};

struct Cell
{
    char ch{' '};
    CellAttr attr{};
};

class Screen
{
public:
    Screen(std::size_t rows = 24, std::size_t cols = 80) noexcept;

    void putChar(char c, const CellAttr &attr) noexcept;
    void putString(const char *data, std::size_t len, const CellAttr &attr) noexcept;

    void resize(std::size_t rows, std::size_t cols) noexcept;

    void renderToFd(int fd) const noexcept;

    std::size_t rows() const noexcept;
    std::size_t cols() const noexcept;

    const std::vector<std::vector<Cell>> &cells() const noexcept;

    void setCursor(std::size_t row, std::size_t col) noexcept;
    std::size_t cursorRow() const noexcept;
    std::size_t cursorCol() const noexcept;
    void saveCursor() noexcept;
    void restoreCursor() noexcept;

    enum class EraseMode { ToEnd = 0, FromStart = 1, All = 2 };
    void clearScreen(EraseMode mode) noexcept;
    void clearLine(EraseMode mode) noexcept;

    void setScrollRegion(std::size_t top, std::size_t bottom) noexcept;

    void setHistoryLimit(std::size_t limit) noexcept;
    std::size_t historyLimit() const noexcept;
    std::size_t historySize() const noexcept;

    void scrollbackUp(std::size_t lines) noexcept;
    void scrollbackDown(std::size_t lines) noexcept;
    void scrollbackToLive() noexcept;

    void getVisible(std::vector<std::vector<Cell>> &out) const noexcept;

private:
    std::size_t m_rows;
    std::size_t m_cols;
    std::vector<std::vector<Cell>> m_cells;
    std::size_t m_row{0};
    std::size_t m_col{0};

    std::size_t m_saved_row{0};
    std::size_t m_saved_col{0};
    CellAttr m_saved_attr{};

    std::size_t m_scroll_top{0};
    std::size_t m_scroll_bottom{0};
    std::deque<std::vector<Cell>> m_history;
    std::size_t m_history_limit{1000};
    std::size_t m_scrollback{0};

    void scroll() noexcept;
};

}

#endif
