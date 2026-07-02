#ifndef SERENITTY_PARSER_HPP
#define SERENITTY_PARSER_HPP

#include <cstddef>
#include <vector>
#include "screen.hpp"

namespace serenitty
{
class Screen;

class Parser
{
public:
    explicit Parser(Screen &screen) noexcept;

    void feed(const char *data, std::size_t len) noexcept;

private:
    Screen &m_screen;
    enum class ParserState { Ground, Esc, Csi };

    struct State
    {
        ParserState state{ParserState::Ground};
        std::vector<int> params;
        int currentParam{0};
        bool hasParam{false};
        CellAttr curAttr{};
        std::size_t saved_row{0};
        std::size_t saved_col{0};
        bool privateMode{false};
    };

    State m_state;

    void flushParam();
    void handleCsi(char final);
};

}

#endif
