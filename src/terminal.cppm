// One program on a terminal of its own: its bytes made a screen (luban.term), the screen given to the grid as cells,
// and what a person types given to the program.
export module luban.os:terminal;

import std;
import luban.term;
import openhal.terminal;
import omui.core;
import omui.ui.text_grid;

export namespace luban::os {

// The terminal's colours: its ground is the interface's (brand_theme), in light and in dark.
struct Palette {
    std::array<std::uint32_t, 16> ansi{0x1d1f23, 0xe06c75, 0x98c379, 0xe5c07b, 0x7aa2f7, 0xc678dd, 0x56b6c2, 0xabb2bf,
                                       0x6b6890, 0xef7a85, 0xa9d68b, 0xf0cf8c, 0x94b4ff, 0xd48ce8, 0x67c6d2, 0xe9e7f5};
    std::uint32_t foreground{0xe9e7f5};
    std::uint32_t background{0x13121f};
    std::uint32_t cursor{0x8b85ff};

    [[nodiscard]] static Palette of(bool dark) {
        if (dark) return {};
        return {.ansi = {0x1e1b4b, 0xb4233f, 0x256a43, 0x8a5a00, 0x2f49c8, 0x83309f, 0x0b6379, 0x6b6890,
                         0x4b4872, 0xc93a55, 0x2f7d4f, 0x9a6700, 0x4460dd, 0x9a45b8, 0x107c97, 0x2d2a5a},
                .foreground = 0x1e1b4b,
                .background = 0xfaf9f6,
                .cursor = 0x4f46e5};
    }
};

class Terminal {
public:
    // `posts` hands a function to the interface's thread from any; `changed` is called there after the screen did.
    static std::expected<std::unique_ptr<Terminal>, std::string> start(openhal::terminal::Program program, openhal::terminal::Size size,
                                                                       std::function<void(std::function<void()>)> posts, std::function<void()> changed,
                                                                       Palette palette = {});
    ~Terminal();

    void resize(openhal::terminal::Size size);
    void type(std::string_view bytes);
    // Keys as the grid names them: a letter, a digit, or "Enter", "Up" …; with the modifiers held.
    void key(std::string_view name, bool shift, bool ctrl, bool alt);
    void paste(std::string_view text);
    void recolour(const Palette& palette);
    // A line of the application's own on the screen, after what the program wrote; no program is given it.
    void note(std::string_view line);

    [[nodiscard]] std::string title() const;
    [[nodiscard]] std::optional<openhal::terminal::Status> ended() const;
    [[nodiscard]] std::shared_ptr<const omui::cells::Source> source() const;
    // What the screen says now, a row a line: for a test.
    [[nodiscard]] std::string text() const;

    struct State;

private:
    Terminal() = default;
    std::shared_ptr<State> state_;
};

// A grid's key as a program is sent it: nothing where the grid's `typed` carries it.
std::string bytes_of_key(std::string_view name, bool shift, bool ctrl, bool alt, bool application_cursor);

}  // namespace luban::os
