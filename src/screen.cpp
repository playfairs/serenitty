#include <serenitty/screen.hpp>

#include <algorithm>
#include <unistd.h>

using namespace serenitty;

Screen::Screen(std::size_t rows, std::size_t cols) noexcept
    : m_rows(rows), m_cols(cols), m_cells(rows, std::vector<Cell>(cols)), m_scroll_top(0), m_scroll_bottom(rows ? rows - 1 : 0)
{
}

void Screen::scroll() noexcept
{
    if (m_cells.empty())
        return;
    m_history.push_back(std::move(m_cells.front()));
    if (m_history.size() > m_history_limit)
        m_history.pop_front();
    m_cells.erase(m_cells.begin());
    m_cells.emplace_back(std::vector<Cell>(m_cols));
    if (m_row > 0)
        --m_row;
}

void Screen::putChar(char c, const CellAttr &attr) noexcept
{
    if (c == '\n')
    {
        m_col = 0;
        if (++m_row >= m_rows)
        {
            scroll();
            m_row = m_rows - 1;
        }
        return;
    }
    if (c == '\r')
    {
        m_col = 0;
        return;
    }
    if (c == '\b')
    {
        if (m_col > 0)
            --m_col;
        m_cells[m_row][m_col].ch = ' ';
        m_cells[m_row][m_col].attr = attr;
        return;
    }
    if (c == '\t')
    {
        const int tab = 8;
        int next = ((m_col / tab) + 1) * tab;
        while (m_col < (std::size_t)next)
        {
            m_cells[m_row][m_col].ch = ' ';
            m_cells[m_row][m_col].attr = attr;
            if (++m_col >= m_cols)
            {
                m_col = 0;
                if (++m_row >= m_rows)
                {
                    scroll();
                    m_row = m_rows - 1;
                }
            }
        }
        return;
    }

    if (m_col >= m_cols)
    {
        m_col = 0;
        if (++m_row >= m_rows)
        {
            scroll();
            m_row = m_rows - 1;
        }
    }
    m_cells[m_row][m_col].ch = c;
    m_cells[m_row][m_col].attr = attr;
    ++m_col;
}

void Screen::putString(const char *data, std::size_t len, const CellAttr &attr) noexcept
{
    for (std::size_t i = 0; i < len; ++i)
        putChar(data[i], attr);
}

void Screen::resize(std::size_t rows, std::size_t cols) noexcept
{
    std::vector<std::vector<Cell>> new_cells(rows, std::vector<Cell>(cols));
    std::size_t old_rows = m_rows;
    std::size_t old_cols = m_cols;

    if (rows < old_rows)
    {
        std::size_t drop = old_rows - rows;
        for (std::size_t i = 0; i < drop && i < m_cells.size(); ++i)
        {
            m_history.push_back(m_cells[i]);
            if (m_history.size() > m_history_limit)
                m_history.pop_front();
        }
    }

    std::size_t row_offset = 0;
    if (old_rows > rows)
        row_offset = old_rows - rows;

    for (std::size_t r = 0; r < rows; ++r)
    {
        std::size_t src_r = r + row_offset;
        if (src_r < old_rows && src_r < m_cells.size())
        {
            for (std::size_t c = 0; c < cols; ++c)
            {
                if (c < old_cols)
                    new_cells[r][c] = m_cells[src_r][c];
                else
                    new_cells[r][c] = Cell();
            }
        }
        else
        {
            for (std::size_t c = 0; c < cols; ++c)
                new_cells[r][c] = Cell();
        }
    }

    m_rows = rows;
    m_cols = cols;
    m_cells = std::move(new_cells);

    if (m_row >= m_rows)
        m_row = m_rows ? m_rows - 1 : 0;
    if (m_col >= m_cols)
        m_col = m_cols ? m_cols - 1 : 0;
}

void Screen::renderToFd(int fd) const noexcept
{
    for (std::size_t r = 0; r < m_rows; ++r)
    {
        for (std::size_t c = 0; c < m_cols; ++c)
        {
            char ch = m_cells[r][c].ch;
            ssize_t w = write(fd, &ch, 1);
            (void)w;
        }
        if (r + 1 < m_rows)
            write(fd, "\n", 1);
    }
}

std::size_t Screen::rows() const noexcept { return m_rows; }
std::size_t Screen::cols() const noexcept { return m_cols; }

const std::vector<std::vector<Cell>> &Screen::cells() const noexcept
{
    return m_cells;
}

void Screen::setHistoryLimit(std::size_t limit) noexcept
{
    m_history_limit = limit;
    while (m_history.size() > m_history_limit)
        m_history.pop_front();
}

std::size_t Screen::historyLimit() const noexcept { return m_history_limit; }

std::size_t Screen::historySize() const noexcept { return m_history.size(); }

void Screen::scrollbackUp(std::size_t lines) noexcept
{
    m_scrollback = std::min(m_scrollback + lines, m_history.size());
}

void Screen::scrollbackDown(std::size_t lines) noexcept
{
    if (lines >= m_scrollback)
        m_scrollback = 0;
    else
        m_scrollback -= lines;
}

void Screen::scrollbackToLive() noexcept { m_scrollback = 0; }

void Screen::getVisible(std::vector<std::vector<Cell>> &out) const noexcept
{
    out.clear();
    std::size_t hist = m_history.size();
    std::size_t rows = m_rows;
    std::size_t take_from_history = std::min(m_scrollback, hist);
    std::size_t hist_start = (hist >= m_scrollback) ? (hist - m_scrollback) : 0;
    for (std::size_t i = hist_start; i < hist; ++i)
        out.push_back(m_history[i]);
    for (std::size_t r = 0; r < m_cells.size(); ++r)
        out.push_back(m_cells[r]);
    if (out.size() > rows)
    {
        out.erase(out.begin(), out.begin() + (out.size() - rows));
    }
}

void Screen::setCursor(std::size_t row, std::size_t col) noexcept
{
    if (row < m_rows)
        m_row = row;
    if (col < m_cols)
        m_col = col;
}

std::size_t Screen::cursorRow() const noexcept { return m_row; }
std::size_t Screen::cursorCol() const noexcept { return m_col; }

void Screen::saveCursor() noexcept
{
    m_saved_row = m_row;
    m_saved_col = m_col;
    if (m_row < m_rows && m_col < m_cols)
        m_saved_attr = m_cells[m_row][m_col].attr;
}

void Screen::restoreCursor() noexcept
{
    m_row = std::min(m_saved_row, m_rows ? m_rows - 1 : 0);
    m_col = std::min(m_saved_col, m_cols ? m_cols - 1 : 0);
}

void Screen::clearScreen(EraseMode mode) noexcept
{
    if (mode == EraseMode::All)
    {
        for (auto &row : m_cells)
            for (auto &cell : row)
                cell = Cell();
        m_row = 0;
        m_col = 0;
        return;
    }
    if (mode == EraseMode::ToEnd)
    {
        for (std::size_t r = m_row; r < m_rows; ++r)
        {
            std::size_t start = (r == m_row) ? m_col : 0;
            for (std::size_t c = start; c < m_cols; ++c)
                m_cells[r][c] = Cell();
        }
        return;
    }
    if (mode == EraseMode::FromStart)
    {
        for (std::size_t r = 0; r <= m_row && r < m_rows; ++r)
        {
            std::size_t end = (r == m_row) ? m_col : m_cols;
            for (std::size_t c = 0; c < end; ++c)
                m_cells[r][c] = Cell();
        }
        return;
    }
}

void Screen::clearLine(EraseMode mode) noexcept
{
    if (m_row >= m_rows)
        return;
    if (mode == EraseMode::All)
    {
        for (auto &cell : m_cells[m_row])
            cell = Cell();
        return;
    }
    if (mode == EraseMode::ToEnd)
    {
        for (std::size_t c = m_col; c < m_cols; ++c)
            m_cells[m_row][c] = Cell();
        return;
    }
    if (mode == EraseMode::FromStart)
    {
        for (std::size_t c = 0; c <= m_col && c < m_cols; ++c)
            m_cells[m_row][c] = Cell();
        return;
    }
}

void Screen::setScrollRegion(std::size_t top, std::size_t bottom) noexcept
{
    m_scroll_top = std::min(top, m_rows ? m_rows - 1 : 0);
    m_scroll_bottom = std::min(bottom, m_rows ? m_rows - 1 : 0);
}
