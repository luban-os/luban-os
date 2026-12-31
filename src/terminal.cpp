module luban.os;

import std;
import luban.term;
import openhal.terminal;
import openhal.terminal.pty.session;
import omui.core;
import omui.ui.text_grid;

namespace luban::os {
namespace {

namespace term = luban::term;

std::string utf8(char32_t c) {
    std::string out;
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) out += static_cast<char>(0xc0 | (c >> 6)), out += static_cast<char>(0x80 | (c & 0x3f));
    else if (c < 0x10000) out += static_cast<char>(0xe0 | (c >> 12)), out += static_cast<char>(0x80 | ((c >> 6) & 0x3f)), out += static_cast<char>(0x80 | (c & 0x3f));
    else out += static_cast<char>(0xf0 | (c >> 18)), out += static_cast<char>(0x80 | ((c >> 12) & 0x3f)), out += static_cast<char>(0x80 | ((c >> 6) & 0x3f)), out += static_cast<char>(0x80 | (c & 0x3f));
    return out;
}

omui::Color colour(std::uint32_t rgb) {
    return omui::Color{static_cast<float>((rgb >> 16) & 0xff) / 255.0f, static_cast<float>((rgb >> 8) & 0xff) / 255.0f, static_cast<float>(rgb & 0xff) / 255.0f, 1.0f};
}

// xterm's 256: the sixteen, a cube of six levels, and greys.
std::uint32_t indexed(std::uint32_t n, const Palette& palette) {
    if (n < 16) return palette.ansi[n];
    if (n < 232) {
        constexpr std::array<std::uint32_t, 6> level{0, 95, 135, 175, 215, 255};
        n -= 16;
        return level[n / 36] << 16 | level[(n / 6) % 6] << 8 | level[n % 6];
    }
    const std::uint32_t grey = 8 + (n - 232) * 10;
    return grey << 16 | grey << 8 | grey;
}

omui::Color colour_of(const term::Color& of, std::uint32_t otherwise, const Palette& palette) {
    switch (of.kind) {
        case term::Color::Kind::Indexed: return colour(indexed(of.value, palette));
        case term::Color::Kind::Rgb: return colour(of.value);
        default: return colour(otherwise);
    }
}

// Rows of a program's own screen are another text than the shell's: far from them, so that what was chosen is let go.
constexpr std::int64_t kOwnScreen = std::int64_t{1} << 40;

// A program may write faster than its screen is made. What waits is bounded (then the program waits, as at any
// terminal), and the interface's thread makes a screen of it for a part of a frame at a time.
constexpr std::size_t kWaiting = std::size_t{1} << 20;
constexpr std::size_t kSlice = std::size_t{1} << 15;
constexpr auto        kTakesFor = std::chrono::milliseconds(3);

}  // namespace

struct Terminal::State final : omui::cells::Source, std::enable_shared_from_this<Terminal::State> {
    Palette                                             palette;
    std::uint64_t                                       coloured{0};    // another with another palette
    std::function<void(std::function<void()>)>          posts;
    std::function<void()>                               changed;
    std::unique_ptr<openhal::terminal::pty::Session>    session;
    term::Screen                                        screen{24, 80};    // the interface's thread alone
    std::optional<openhal::terminal::Status>            status;
    std::mutex                                          guard;             // of the three below
    std::string                                         written;           // by the program, not yet on the screen
    bool                                                posted{false};     // a take is on its way
    bool                                                gone{false};
    std::condition_variable                             room;              // in `written`, or none is needed any more

    // From the session's thread: kept for the screen, once there is room.
    void hears(std::string_view bytes) {
        std::unique_lock held{guard};
        room.wait(held, [&] { return gone || written.size() < kWaiting; });
        if (gone) return;
        written += bytes;
        asks_to_take(held);
    }
    void asks_to_take(std::unique_lock<std::mutex>& held) {
        if (std::exchange(posted, true)) return;
        held.unlock();
        posts([weak = weak_from_this()] {
            const auto now = weak.lock();
            if (!now) return;
            {
                const std::scoped_lock again{now->guard};
                now->posted = false;
                if (now->gone) return;
            }
            (void)now->take();
        });
    }
    // On the interface's thread. Whether all there was is on the screen; what is not is asked for again.
    bool take() {
        const auto until = std::chrono::steady_clock::now() + kTakesFor;
        for (bool all = false; !all;) {
            std::string bytes;
            {
                std::unique_lock held{guard};
                if (written.size() <= kSlice) bytes.swap(written);
                else bytes.assign(written, 0, kSlice), written.erase(0, kSlice);
                all = written.empty();
            }
            room.notify_one();
            screen.feed(bytes);
            if (const auto replies = screen.take_replies(); !replies.empty() && session) (void)session->type(std::as_bytes(std::span(replies)));
            if (!all && std::chrono::steady_clock::now() >= until) {
                std::unique_lock held{guard};
                asks_to_take(held);
                held = {};
                if (changed) changed();
                return false;
            }
        }
        if (changed) changed();
        return true;
    }
    // The program is over: said once all it wrote is on the screen.
    void ends(openhal::terminal::Status with) {
        posts([weak = weak_from_this(), with] {
            const auto now = weak.lock();
            if (!now || now->is_gone()) return;
            if (!now->take()) return now->ends(with);
            now->status = with;
            if (now->changed) now->changed();
        });
    }
    [[nodiscard]] bool is_gone() {
        const std::scoped_lock held{guard};
        return gone;
    }

    // ── what the grid reads ──
    [[nodiscard]] std::int64_t history() const { return screen.alternate() ? 0 : static_cast<std::int64_t>(screen.scrollback()); }
    [[nodiscard]] std::int64_t first() const { return screen.alternate() ? kOwnScreen : 0; }
    [[nodiscard]] int columns() const override { return screen.cols(); }
    [[nodiscard]] omui::cells::Rows rows() const override { return {first(), first() + history() + screen.rows()}; }
    [[nodiscard]] const term::Cell* cell_at(std::int64_t row, int column) const {
        const auto at = row - first();
        if (at < history()) {
            const auto& line = screen.history_line(static_cast<std::size_t>(at));
            return column < static_cast<int>(line.size()) ? &line[static_cast<std::size_t>(column)] : nullptr;
        }
        const auto on = static_cast<int>(at - history());
        return on < screen.rows() && column < screen.cols() ? &screen.at(on, column) : nullptr;
    }
    // A row is another whenever what it shows is.
    [[nodiscard]] std::uint64_t revision(std::int64_t row) const override {
        std::uint64_t hash = 1469598103934665603ull ^ coloured;
        const auto    mix = [&](std::uint64_t value) { hash = (hash ^ value) * 1099511628211ull; };
        for (int column = 0; column < screen.cols(); ++column) {
            const auto* const cell = cell_at(row, column);
            if (!cell) break;
            mix(cell->ch), mix(cell->attrs);
            mix(static_cast<std::uint64_t>(cell->fg.kind) << 32 | cell->fg.value);
            mix(static_cast<std::uint64_t>(cell->bg.kind) << 32 | cell->bg.value);
        }
        return hash;
    }
    void read(std::int64_t row, std::span<omui::cells::Cell> cells) const override {
        for (int column = 0; column < static_cast<int>(cells.size()); ++column) {
            auto&             out = cells[static_cast<std::size_t>(column)];
            const auto* const cell = cell_at(row, column);
            out = omui::cells::Cell{};
            out.foreground = colour(palette.foreground);
            out.background = colour(palette.background);
            if (!cell) continue;
            out.text = cell->continuation ? std::string{} : utf8(cell->ch == 0 ? U' ' : cell->ch);
            out.foreground = colour_of(cell->fg, palette.foreground, palette);
            out.background = colour_of(cell->bg, palette.background, palette);
            if (cell->attrs & term::Bold) out.style |= omui::cells::style::bold;
            if (cell->attrs & term::Italic) out.style |= omui::cells::style::italic;
            if (cell->attrs & term::Underline) out.style |= omui::cells::style::underline;
            if (cell->attrs & term::Strike) out.style |= omui::cells::style::strikethrough;
            if (cell->attrs & term::Inverse) out.style |= omui::cells::style::inverse;
            if (cell->attrs & term::Hidden) out.text = " ";
        }
    }
    [[nodiscard]] std::optional<omui::cells::Cursor> cursor() const override {
        if (!screen.cursor_visible() || status) return std::nullopt;
        const auto shape = screen.cursor_shape() == term::Screen::CursorShape::Bar ? omui::cells::CursorShape::bar
                         : screen.cursor_shape() == term::Screen::CursorShape::Underline ? omui::cells::CursorShape::underline
                                                                                         : omui::cells::CursorShape::block;
        return omui::cells::Cursor{.at = {first() + history() + screen.cursor_row(), screen.cursor_col()}, .shape = shape, .color = colour(palette.cursor)};
    }
};

std::expected<std::unique_ptr<Terminal>, std::string> Terminal::start(openhal::terminal::Program program, openhal::terminal::Size size,
                                                                      std::function<void(std::function<void()>)> posts, std::function<void()> changed,
                                                                      Palette palette) {
    auto state = std::make_shared<State>();
    state->palette = palette;
    state->posts = std::move(posts);
    state->changed = std::move(changed);
    state->screen = term::Screen{size.rows, size.cols};
    // The session's thread tells what was written; the interface's thread makes a screen of it.
    const auto output = [weak = std::weak_ptr(state)](std::span<const std::byte> bytes) {
        if (const auto held = weak.lock()) held->hears({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
    };
    const auto ended = [weak = std::weak_ptr(state)](openhal::terminal::Status status) {
        if (const auto held = weak.lock(); held && !held->is_gone()) held->ends(status);
    };
    auto session = openhal::terminal::pty::run(program, size, output, ended);
    if (!session) return std::unexpected(session.error());
    state->session = std::move(*session);
    auto out = std::unique_ptr<Terminal>(new Terminal);
    out->state_ = std::move(state);
    return out;
}

Terminal::~Terminal() {
    if (!state_) return;
    {
        const std::scoped_lock held{state_->guard};
        state_->gone = true;
    }
    state_->room.notify_all();    // (the session's thread may wait for room: nothing more is read)
    state_->changed = {};
    state_->session.reset();    // ends the program and waits for it
}

void Terminal::resize(openhal::terminal::Size size) {
    if (size.cols == 0 || size.rows == 0 || (size.cols == state_->screen.cols() && size.rows == state_->screen.rows())) return;
    state_->screen.resize(size.rows, size.cols);
    if (state_->session) (void)state_->session->resize(size);
    if (state_->changed) state_->changed();
}

void Terminal::type(std::string_view bytes) {
    if (!bytes.empty() && state_->session) (void)state_->session->type(std::as_bytes(std::span(bytes)));
}

void Terminal::note(std::string_view line) {
    {
        const std::scoped_lock guard{state_->guard};
        state_->written += std::format("\r\n\x1b[0;2m{}\x1b[0m\r\n", line);
    }
    (void)state_->take();
}

std::string bytes_of_key(std::string_view name, bool shift, bool ctrl, bool alt, bool application_cursor) {
    std::string key(name);
    if (key.size() == 1 && !shift) key[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(key[0])));
    if (key == "Space") key = " ";
    return term::encode_key(key, (shift ? 1u : 0u) | (ctrl ? 2u : 0u) | (alt ? 4u : 0u), application_cursor);
}

void Terminal::key(std::string_view name, bool shift, bool ctrl, bool alt) {
    type(bytes_of_key(name, shift, ctrl, alt, state_->screen.application_cursor()));
}

void Terminal::paste(std::string_view text) { type(term::encode_paste(text, state_->screen.bracketed_paste())); }

void Terminal::recolour(const Palette& palette) {
    state_->palette = palette;
    ++state_->coloured;
    if (state_->changed) state_->changed();
}

std::string Terminal::title() const { return state_->screen.title(); }
std::optional<openhal::terminal::Status> Terminal::ended() const { return state_->status; }
std::shared_ptr<const omui::cells::Source> Terminal::source() const { return state_; }

std::string Terminal::text() const {
    std::string out;
    const auto  rows = state_->rows();
    for (auto row = rows.first; row < rows.end; ++row) out += omui::cells::text_of(*state_, row) + "\n";
    return out;
}

}  // namespace luban::os
