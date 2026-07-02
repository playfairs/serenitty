#include <serenitty/parser.hpp>
#include <serenitty/screen.hpp>

#include <cctype>
#include <vector>

using namespace serenitty;

Parser::Parser(Screen &screen) noexcept
    : m_screen(screen)
{
    m_state = {};
    m_state.privateMode = false;
}

void Parser::flushParam()
{
    m_state.params.push_back(m_state.hasParam ? m_state.currentParam : 0);
    m_state.currentParam = 0;
    m_state.hasParam = false;
}

void Parser::handleCsi(char final)
{
    auto &p = m_state.params;
    if (!m_state.privateMode && final == 's')
    {
        m_screen.saveCursor();
        m_state.params.clear();
        return;
    }
    if (!m_state.privateMode && final == 'u')
    {
        m_screen.restoreCursor();
        m_state.params.clear();
        return;
    }
    if (final == 'm')
    {
        if (p.empty())
            p.push_back(0);
        for (size_t i = 0; i < p.size(); ++i)
        {
            int v = p[i];
            if (v == 0)
            {
                m_state.curAttr = CellAttr();
            }
            else if (v == 1)
            {
                m_state.curAttr.bold = true;
            }
            else if (v >= 30 && v <= 37)
            {
                m_state.curAttr.fg = static_cast<uint8_t>(v - 30);
                m_state.curAttr.fg_is_rgb = false;
            }
            else if (v >= 40 && v <= 47)
            {
                m_state.curAttr.bg = static_cast<uint8_t>(v - 40);
                m_state.curAttr.bg_is_rgb = false;
            }
            else if (v >= 90 && v <= 97)
            {
                m_state.curAttr.fg = static_cast<uint8_t>((v - 90) + 8);
                m_state.curAttr.fg_is_rgb = false;
            }
            else if (v >= 100 && v <= 107)
            {
                m_state.curAttr.bg = static_cast<uint8_t>((v - 100) + 8);
                m_state.curAttr.bg_is_rgb = false;
            }
            else if (v == 39)
            {
                m_state.curAttr.fg = 7;
                m_state.curAttr.fg_is_rgb = false;
            }
            else if (v == 49)
            {
                m_state.curAttr.bg = 0;
                m_state.curAttr.bg_is_rgb = false;
            }
            else if (v == 38 || v == 48)
            {
                bool is_fg = (v == 38);
                if (i + 1 < p.size())
                {
                    int mode = p[i + 1];
                    if (mode == 5 && i + 2 < p.size())
                    {
                        int idx = p[i + 2];
                        if (is_fg)
                        {
                            m_state.curAttr.fg = static_cast<uint8_t>(idx);
                            m_state.curAttr.fg_is_rgb = false;
                        }
                        else
                        {
                            m_state.curAttr.bg = static_cast<uint8_t>(idx);
                            m_state.curAttr.bg_is_rgb = false;
                        }
                        i += 2;
                    }
                    else if (mode == 2 && i + 4 < p.size())
                    {
                        int r = p[i + 2];
                        int g = p[i + 3];
                        int b = p[i + 4];
                        uint32_t rgb = ((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF);
                        if (is_fg)
                        {
                            m_state.curAttr.fg_rgb = rgb;
                            m_state.curAttr.fg_is_rgb = true;
                        }
                        else
                        {
                            m_state.curAttr.bg_rgb = rgb;
                            m_state.curAttr.bg_is_rgb = true;
                        }
                        i += 4;
                    }
                }
            }
        }
    }
    else if (final == 'A' || final == 'B' || final == 'C' || final == 'D')
    {
        int n = p.empty() ? 1 : p[0];
        if (final == 'A')
        {
            if (m_screen.rows())
                m_screen.setCursor((m_screen.rows() + m_screen.rows() - n) % m_screen.rows(), 0);
        }
        else if (final == 'B')
        {
            m_screen.setCursor(std::min<std::size_t>(m_screen.rows() - 1, n + 0), 0);
        }
        else if (final == 'C')
        {
        }
        else if (final == 'D')
        {
        }
    }
    else if (final == 'H' || final == 'f')
    {
        std::size_t r = 1, c = 1;
        if (p.size() >= 1 && p[0] > 0)
            r = static_cast<std::size_t>(p[0]);
        if (p.size() >= 2 && p[1] > 0)
            c = static_cast<std::size_t>(p[1]);
        m_screen.setCursor(std::max<std::size_t>(0, r - 1), std::max<std::size_t>(0, c - 1));
    }
    else if (final == 'J')
    {
        int mode = p.empty() ? 0 : p[0];
        m_screen.clearScreen(static_cast<Screen::EraseMode>(mode));
    }
    else if (final == 'K')
    {
        int mode = p.empty() ? 0 : p[0];
        m_screen.clearLine(static_cast<Screen::EraseMode>(mode));
    }
    else if ((final == 'h' || final == 'l') && m_state.privateMode)
    {
        for (int v : p)
        {
            if (v == 2004)
            {
            }
            else if (v == 1049)
            {
                if (final == 'h')
                    m_screen.setScrollRegion(0, m_screen.rows() ? m_screen.rows() - 1 : 0);
                else
                    m_screen.setScrollRegion(0, m_screen.rows() ? m_screen.rows() - 1 : 0);
            }
        }
    }
    m_state.params.clear();
}

void Parser::feed(const char *data, std::size_t len) noexcept
{
    for (std::size_t i = 0; i < len; ++i)
    {
        unsigned char ch = static_cast<unsigned char>(data[i]);
        if (m_state.state == ParserState::Ground)
        {
            if (ch == 0x1B)
            {
                m_state.state = ParserState::Esc;
                continue;
            }
            if (ch == '\r')
            {
                m_screen.setCursor(m_screen.rows() ? m_screen.rows() - 1 : 0, 0);
                continue;
            }
            if (ch == '\n')
            {
                m_screen.putChar('\n', m_state.curAttr);
                continue;
            }
            if (ch == '\b')
            {
                m_screen.putChar('\b', m_state.curAttr);
                continue;
            }
            if (ch == '\t')
            {
                m_screen.putChar('\t', m_state.curAttr);
                continue;
            }
            if (ch >= 0x20)
            {
                m_screen.putChar((char)ch, m_state.curAttr);
            }
        }
        else if (m_state.state == ParserState::Esc)
        {
            if (ch == '[')
            {
                m_state.state = ParserState::Csi;
                m_state.params.clear();
                m_state.currentParam = 0;
                m_state.hasParam = false;
                m_state.privateMode = false;
                continue;
            }
            else
            {
                m_state.state = ParserState::Ground;
            }
        }
        else if (m_state.state == ParserState::Csi)
        {
            if (ch == '?')
            {
                m_state.privateMode = true;
                continue;
            }
            if (ch >= '0' && ch <= '9')
            {
                m_state.hasParam = true;
                m_state.currentParam = m_state.currentParam * 10 + (ch - '0');
                continue;
            }
            if (ch == ';')
            {
                flushParam();
                continue;
            }
            if (m_state.hasParam)
                flushParam();
            handleCsi((char)ch);
            m_state.state = ParserState::Ground;
            continue;
        }
    }
}

