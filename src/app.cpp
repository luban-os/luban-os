module luban.os;

import std;
import mcpplibs.os.env;
import mcpplibs.os.fs;
import mlibs.ts;
import omui;
import omui.lang.ts;
import omui.ui.text_grid;
import openhal.terminal;

namespace luban::os {
namespace {

using omui::Element;
using omui::Row;
using omui::Value;

const omui::Dim      kWhole{mlibs::layout::Length::percent(100)};
constexpr float      kNarrowBelow = 720.0f;
constexpr float      kCard = 440.0f;    // how wide a card is where there is room
constexpr float      kTabToClose = 120.0f;    // a tab narrower than this has a close button only when shown
constexpr auto       kReopenFor = omui::seconds(30);    // how long a closed terminal can be had back
constexpr int        kWholeColumns = 40;    // of a request: what the title bar shows whole
constexpr std::string_view kEdition = "core";  // what the first start makes, without asking
// What runs in a system for its terminal: the welcome in place of all that was said before it ($1 beside Mui, $2 where
// the terminal is narrower), then the system's own shell as a person's comes (fish without its own greeting), in that
// person's home.
constexpr std::string_view kEnter = R"sh(printf '\033[H\033[2J\033[3J'
cols=$(stty size 2>/dev/null); cols=${cols#* }
[ "${cols:-80}" -ge 48 ] || shift
. /etc/os-release 2>/dev/null
printf "$1" "${PRETTY_NAME:-Linux}"
cd "$HOME" 2>/dev/null
who=$(head -n 1 /etc/luban/login 2>/dev/null)
s=/bin/sh
while IFS=: read -r n _ _ _ _ _ c; do [ "$n" = "${who:-root}" ] && [ -x "$c" ] && s=$c && break; done </etc/passwd
case $s in */fish) exec "$s" -C "set -g fish_greeting" ;; *) exec "$s" ;; esac)sh";
constexpr float      kKeys = 104.0f;  // the two rows of keys, which the floating Mui stays above
constexpr auto       kGladFor = omui::seconds(1.5);

std::string text_of(const Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? std::string(one->as_string()) : std::string{};
}
std::int64_t int_of(const Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? one->as_int() : 0;
}
std::int64_t now_seconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

// Whether a request is read whole on a line of the title bar (a wide character takes two columns). One that is not is
// let through only where all of it is shown.
bool fits_a_line(std::string_view words) {
    int columns = 0;
    for (const char byte : words) {
        const auto unit = static_cast<unsigned char>(byte);
        if (byte == '\n') return false;
        if ((unit & 0xC0) == 0x80) continue;    // (the rest of a character counted)
        columns += unit < 0x80 ? 1 : 2;
    }
    return columns <= kWholeColumns;
}

// Says where it is laid out, how large, and whether it is drawn dark: the views take another shape below a width, the
// floating Mui keeps within it, and the terminals' colours follow the appearance. It covers what fills the window.
struct Measured {
    static constexpr std::string_view name = "luban-measured";
    omui::Services* services = nullptr;
    omui::NodeId    node;
    omui::Rect      box{0, 0, -1, -1};
    mutable bool    dark = false;
    bool            said_dark = false;
    void mount(omui::Services& s, omui::NodeId n) { services = &s, node = n; }
    void laid_out() {
        const omui::Rect now = services->bounds(node);
        if (now.x == box.x && now.y == box.y && now.width == box.width && now.height == box.height && dark == said_dark) return;
        box = now, said_dark = dark;
        services->emit(node, "measured", Value{}.set("x", static_cast<double>(now.x)).set("y", static_cast<double>(now.y))
                                             .set("width", static_cast<double>(now.width)).set("height", static_cast<double>(now.height)).set("dark", dark));
    }
    void style(const omui::Theme& theme, mlibs::layout::Style& s) const {
        dark = theme.dark;
        s.direction = mlibs::layout::Direction::column;
    }
};

}  // namespace

std::vector<std::string> machine_shell() {
    if (const auto said = mcpplibs::os::env::get("SHELL"); said && !said->empty()) return {*said};
    if (std::filesystem::exists("/system/bin/sh")) return {"/system/bin/sh"};
    if (const auto found = mcpplibs::os::env::find_executable("cmd.exe")) return {mcpplibs::os::fs::generic_utf8(*found)};
    return {"/bin/sh"};
}

struct App::State {
    struct Open {
        std::int64_t                      id { 0 };
        std::string                       system;    // none: of this machine
        std::string                       called;    // until its program says its title
        std::unique_ptr<Terminal>         terminal;
        std::shared_ptr<omui::cells::Lines> shown;   // of a picture's: given, not a program's
        bool                              told { false };    // how its program ended is written on its screen
        omui::Signal<std::int64_t>        changes = omui::signal<std::int64_t>(0);
    };

    Options                     options;
    omui::Runtime*              runtime { nullptr };
    std::unique_ptr<Client>     client;
    std::vector<std::unique_ptr<Open>> open;
    // One closed by hand, its program still running: had back, or ended when its time is over.
    struct Aside {
        std::unique_ptr<Open> one;
        std::uint64_t         ends { 0 };
    };
    std::vector<Aside> aside;    // the one closed last at the end
    std::int64_t                front { 0 }, made { 0 };
    openhal::terminal::Size     size { 80, 24 };
    Facts                       facts;
    std::string                 chosen;
    std::vector<std::string>    troubles;
    std::map<std::string, std::unique_ptr<omui::viewdoc::View>> views;

    omui::Signal<Value> page = omui::signal<Value>(Value(std::string{}));     // the page of the card; none: closed
    // Whether the card is open. Its own signal, which the card writes when it closes itself (Esc, a press elsewhere): a
    // value computed from `page` would be replaced by that write, and the card would never open again.
    omui::Signal<Value> carded = omui::signal<Value>(Value(false));
    omui::Signal<Value> title = omui::signal<Value>(Value(std::string{}));
    omui::Signal<Value> inner = omui::signal<Value>(Value(false));            // it has the way back
    omui::Signal<Value> card_size = omui::signal<Value>(Value{}.set("width", static_cast<double>(kCard)).set("height", std::string("auto")).set("content", 560.0));
    omui::Signal<Value> narrow = omui::signal<Value>(Value(false));
    omui::Signal<Value> reopens = omui::signal<Value>(Value(false));           // a terminal closed just now can be had back
    omui::Signal<Value> adding = omui::signal<Value>(Value(false));            // the title bar's + menu is open
    omui::Signal<Value> colouring = omui::signal<Value>(Value(std::string("own")));  // Mui's
    omui::Signal<Value> on_desktop = omui::signal<Value>(Value(true));         // a phone: she stays over the home screen
    omui::Signal<Value> phone = omui::signal<Value>(Value(false));
    omui::Signal<Value> package_source = omui::signal<Value>(Value(std::string{}));    // where packages come from; none: not ours to say
    float wide = 1180, high = 760;                                            // of the window
    omui::Signal<Value> touch = omui::signal<Value>(Value(false));
    omui::Signal<Value> look = omui::signal<Value>(Value(std::string("system")));
    // The window's buttons: the same on every system ("unified"), or as this one has them ("system").
    omui::Signal<Value>       window_style = omui::signal<Value>(Value(std::string("unified")));
    omui::Signal<omui::WindowFrameControls> frame_controls = omui::signal<omui::WindowFrameControls>(omui::WindowFrameControls::end);
    omui::Signal<omui::WindowFrameLook>     frame_look = omui::signal<omui::WindowFrameLook>(omui::WindowFrameLook::standard);
    omui::Signal<Value> face = omui::signal<Value>(Value(std::string("resting")));
    omui::Signal<Value> dark = omui::signal<Value>(Value(false));
    omui::Signal<Value> banner = omui::signal<Value>(Value{}.set("question", 0).set("title", std::string{}).set("what", std::string{}).set("whole", false));
    omui::Signal<Value> question = omui::signal<Value>(Value{}.set("question", 0).set("title", std::string{}).set("what", std::string{}).set("where", std::string{}));
    omui::Signal<Value> mods = omui::signal<Value>(Value{}.set("ctrl", false).set("alt", false));
    omui::Signal<Value> chosen_one = omui::signal<Value>(Value{}.set("name", std::string{}).set("about", std::string{}).set("runs", 0).set("versions", 0));
    omui::Signal<Value> luban = omui::signal<Value>(Value{}.set("there", true).set("systems", 0).set("agents", 0).set("questions", 0).set("missing", 0).set("grants", 0).set("version", std::string{}));
    omui::Signal<std::int64_t> turned = omui::signal<std::int64_t>(0);    // another when the terminal in front is another
    omui::Signal<Value> panel_width = omui::signal<Value>(Value(320.0));  // of what the floating Mui holds
    std::unique_ptr<Floating> floating;                                  // a phone's, in place of the title bar
    omui::Signal<bool> selected = omui::signal<bool>(false);             // something is chosen in the terminal
    std::int64_t to_focus = 0;                                            // the terminal to be written to once shown
    bool        settled = false;    // the first terminal is where it belongs, or the person chose
    bool        tried = false;      // a system was asked for
    std::string making;             // a system being made, to be entered once it is there
    bool        installing = false;    // the first terminal installs what luban needs (Windows)
    std::string refused;            // why luban did not say which systems there are
    std::string last_system;        // entered last (kept)
    bool glad = false;

    explicit State(Options given) : options{std::move(given)} {}

    void trouble(std::string what) {
        std::println(std::cerr, "luban-os: {}", what);
        troubles.push_back(std::move(what));
    }
    std::function<void(std::function<void()>)> posts() {
        return [queue = &runtime->queue()](std::function<void()> what) { queue->post(std::move(what)); };
    }

    // ── terminals ──
    Open* in_front() {
        const auto found = std::ranges::find(open, front, [](const auto& each) { return each->id; });
        return found == open.end() ? nullptr : found->get();
    }
    // The command that is luban here, with these words.
    std::vector<std::string> luban_words(std::initializer_list<std::string> words) const {
        std::vector<std::string> command = options.device.luban;
        command.insert(command.end(), words);
        return command;
    }
    // A terminal of a system (none: this machine's own), or of the command given.
    void open_terminal(std::string system, std::vector<std::string> argv = {}, std::string_view typed = {}) {
        if (argv.empty()) {
            if (system.empty()) argv = options.device.shell;
            else if (!options.device.luban.empty()) argv = enter_words(system);
        }
        if (argv.empty()) return;
        auto one = std::make_unique<Open>();
        one->id = ++made;
        one->system = std::move(system);
        const auto program = mcpplibs::os::fs::from_utf8(argv.front());
        one->called = one->system.empty() ? mcpplibs::os::fs::generic_utf8(program.filename()) : std::string("shell");
        if (options.programs) {
            openhal::terminal::Program starts{.argv = std::move(argv), .env = {{"TERM", "xterm-256color"}, {"COLORTERM", "truecolor"}}, .cwd = {}};
            if (const auto home = home_directory(); !home.empty()) starts.cwd = home;
            for (const auto& [name, value] : options.device.environment) {
                if (value) starts.env.emplace_back(name, *value);
                if (name == "HOME" && value) starts.cwd = *value;
            }
            if (!one->system.empty() && !options.device.work.empty()) {
                std::error_code ignored;
                std::filesystem::create_directories(options.device.work, ignored);
                if (!ignored) starts.cwd = mcpplibs::os::fs::generic_utf8(options.device.work);
            }
            auto terminal = Terminal::start(std::move(starts), size, posts(), [this, id = one->id] { changed(id); }, Palette::of(dark.peek().as_bool()));
            if (!terminal) return trouble(std::format("no terminal: {}", terminal.error()));
            one->terminal = std::move(*terminal);
            if (!typed.empty()) one->terminal->type(typed);
        }
        front = to_focus = one->id;
        open.push_back(std::move(one));
        turns_card({});
        turned.set(turned.peek() + 1);
        shows_tabs();
    }
    void changed(std::int64_t id) {
        for (const Aside& each : aside)
            if (each.one->id == id) {
                if (each.one->terminal->ended()) drops_aside(id);
                return;
            }
        const auto found = std::ranges::find(open, id, [](const auto& each) { return each->id; });
        if (found == open.end()) return;
        auto& one = **found;
        // A program that ended well takes its tab with it; one that did not stays, so that what it said is read, and
        // how it ended is said under it.
        if (const auto ended = one.terminal->ended(); ended && !ended->signalled && ended->code == 0) return closes(id);
        else if (ended && !std::exchange(one.told, true)) return says_how(*one.terminal, *ended);
        one.changes.set(one.changes.peek() + 1);
        shows_tabs();
    }
    // Why a program that did not end well is gone. On a phone, one ended by force (9, or a shell's 137 for it) was
    // most likely the system's doing: it ends what an application runs past a number of processes.
    void says_how(Terminal& terminal, openhal::terminal::Status status) {
        const bool killed = status.signalled ? status.code == 9 : status.code == 137;
        terminal.note(omui::translate(status.signalled ? "os.ended_signal" : "os.ended_status", Value{}.set("code", status.code)));
        if (killed && options.device.phone) terminal.note(omui::translate("os.ended_by_android", Value{}));
    }
    // The tab goes from the bar; what it held is the caller's.
    std::unique_ptr<Open> takes(std::int64_t id) {
        const auto found = std::ranges::find(open, id, [](const auto& each) { return each->id; });
        if (found == open.end()) return nullptr;
        const auto at = static_cast<std::size_t>(found - open.begin());
        std::unique_ptr<Open> taken = std::move(*found);
        open.erase(found);
        if (front == id) front = open.empty() ? 0 : open[std::min(at, open.size() - 1)]->id;
        turned.set(turned.peek() + 1);
        shows_tabs();
        return taken;
    }
    // Kept until the frame is over: the grid of this turn still reads its rows.
    void lets_end(std::unique_ptr<Open> gone) {
        if (gone) runtime->queue().post([kept = std::shared_ptr<Open>(std::move(gone))] {});
    }
    // A program that is over takes its tab with it.
    void closes(std::int64_t id) { lets_end(takes(id)); }
    // A tab closed by hand, or by an agent: as a browser's, it can be had back. Its program runs on for a while, out of
    // sight, and is ended when that is over. Every one closed has its own while: a close never ends another early
    // (nothing is started by keeping it, so a phone has no more processes than before the close).
    void sets_aside(std::int64_t id) {
        auto taken = takes(id);
        if (!taken) return;
        const auto ends = runtime->after(kReopenFor, [this, id] { drops_aside(id); });
        aside.push_back({std::move(taken), ends});
        reopens.set(Value(true));
    }
    void drops_aside(std::int64_t id) {
        const auto found = std::ranges::find(aside, id, [](const Aside& each) { return each.one->id; });
        if (found == aside.end()) return;
        runtime->cancel(found->ends);
        lets_end(std::move(found->one));
        aside.erase(found);
        reopens.set(Value(!aside.empty()));
    }
    void reopen() {
        if (aside.empty()) return;
        Aside last = std::move(aside.back());
        aside.pop_back();
        runtime->cancel(last.ends);
        front = to_focus = last.one->id;
        open.push_back(std::move(last.one));
        reopens.set(Value(!aside.empty()));
        turns_card({});
        turned.set(turned.peek() + 1);
        shows_tabs();
    }
    void shows_tabs() {
        if (!runtime) return;
        std::vector<Row> rows;
        // A crowd: a tab's share of the bar (less what stands beside the tabs) is too narrow to close it from.
        const bool crowded = static_cast<float>(open.size()) * kTabToClose > wide - (narrow.peek().as_bool() ? 140.0f : 360.0f);
        for (const auto& each : open) {
            auto title = each->terminal ? each->terminal->title() : std::string{};
            if (title.empty()) title = each->called;
            rows.push_back({std::format("tab-{}", each->id), Value{}
                                                                 .set("id", each->id)
                                                                 .set("title", title)
                                                                 .set("system", each->system)
                                                                 .set("color", each->system.empty() ? std::string("#8a8f98") : colour_of(each->system))
                                                                 .set("active", each->id == front)
                                                                 .set("closable", each->id == front || !crowded)
                                                                 .set("roomy", !crowded)});
        }
        put("tabs", std::move(rows));
    }
    // What a person typed, or pressed, for the program in front; Ctrl and Alt of the key row held for the next.
    void typed(std::string_view text) {
        auto* const one = in_front();
        if (!one || !one->terminal) return;
        const bool ctrl = mods.peek().get("ctrl")->as_bool(), alt = mods.peek().get("alt")->as_bool();
        if ((ctrl || alt) && text.size() == 1) one->terminal->key(text, true, ctrl, alt);
        else one->terminal->type(text);
        lets_go();
    }
    void pressed(std::string_view key, bool shift, bool ctrl, bool alt) {
        auto* const one = in_front();
        if (!one || !one->terminal) return;
        one->terminal->key(key, shift, ctrl || mods.peek().get("ctrl")->as_bool(), alt || mods.peek().get("alt")->as_bool());
        lets_go();
    }
    void lets_go() {
        if (mods.peek().get("ctrl")->as_bool() || mods.peek().get("alt")->as_bool()) mods.set(Value{}.set("ctrl", false).set("alt", false));
    }

    // ── what luban says ──
    void put(std::string_view name, std::vector<Row> rows) {
        omui::Model& model = runtime->model(std::string(name));
        if (std::ranges::equal(model.rows(), rows, [](const Row& one, const Row& other) { return one.key == other.key && one.fields == other.fields; })) return;
        omui::batch([&] {
            model.clear();
            if (const auto kept = model.push(std::move(rows)); !kept) trouble(std::format("`{}`: {}", name, kept.error().text()));
        });
    }
    void shows() {
        if (!runtime) return;
        const auto now = now_seconds();
        const auto systems = system_rows(facts.systems, facts.runs, chosen);
        const auto agents = agent_rows(facts.agents, facts.runs, facts.may);
        const auto questions = question_rows(facts.may, now);
        const auto missing = missing_rows(facts.setup);
        put("systems", systems);
        std::vector<std::string> names;
        for (const auto& row : systems) names.push_back(text_of(row.fields, "name"));
        const auto home = names.empty() ? std::string{} : preferred(names);
        // Beside "new terminal", which is one in the home system, the others are offered by name.
        std::vector<Row> others;
        std::ranges::copy_if(systems, std::back_inserter(others), [&](const Row& row) { return text_of(row.fields, "name") != home; });
        put("other_systems", std::move(others));
        put("runs", run_rows(facts.runs, chosen, now));
        put("generations", generation_rows(facts.history, now));
        put("agents", agents);
        put("questions", questions);
        put("grants", grant_rows(facts.may, now));
        put("abilities", missing);
        std::string about;
        std::int64_t runs = 0, versions = 0;
        if (const auto* const all = facts.systems.get("systems"); all && all->list())
            for (const auto& system : *all->list())
                if (text_of(system, "name") == chosen) about = text_of(system, "title").empty() ? text_of(system, "edition") : text_of(system, "title");
        for (const auto& row : systems)
            if (text_of(row.fields, "name") == chosen) runs = int_of(row.fields, "runs");
        if (const auto* const all = facts.history.get("generations"); all && all->list()) versions = static_cast<std::int64_t>(all->list()->size());
        chosen_one.set(Value{}.set("name", chosen).set("about", about).set("runs", runs).set("versions", versions));
        std::int64_t grants = 0;
        if (const auto* const lasting = facts.may.get("lasting"); lasting && lasting->list()) grants = static_cast<std::int64_t>(lasting->list()->size());
        luban.set(Value{}
                      .set("there", usable())
                      .set("carried", !options.device.luban.empty())
                      .set("machine", !options.device.shell.empty())
                      .set("known", known())
                      .set("refused", refused)
                      .set("home", home)
                      .set("systems", static_cast<std::int64_t>(systems.size()))
                      .set("agents", static_cast<std::int64_t>(agents.size()))
                      .set("questions", static_cast<std::int64_t>(questions.size()))
                      .set("missing", static_cast<std::int64_t>(missing.size()))
                      .set("grants", grants)
                      .set("version", text_of(facts.version, "version")));
        if (questions.empty()) banner.set(Value{}.set("question", 0).set("title", std::string{}).set("what", std::string{}).set("whole", false));
        else {
            const auto what = text_of(questions.front().fields, "what");
            banner.set(Value{}.set("question", int_of(questions.front().fields, "question")).set("title", text_of(questions.front().fields, "title")).set("what", what).set("whole", fits_a_line(what)));
        }
        looks_like();
        if (known()) settles(names);
    }
    // ── systems ──
    // Whether luban has said which systems there are.
    [[nodiscard]] bool known() const { return facts.systems.get("systems") != nullptr; }
    [[nodiscard]] std::string preferred(const std::vector<std::string>& names) const {
        return std::ranges::contains(names, last_system) ? last_system : names.front();
    }
    // Once luban has said which systems there are: the first terminal is in one — the one entered last, else the first.
    // Where there is none, a `core` system is made and gone into: nothing is asked. A system asked for is entered once it
    // is there, and only then is it the one entered last: a start closed before that makes it again.
    void settles(const std::vector<std::string>& names) {
        if (!options.programs) return;
        if (!making.empty() && std::ranges::contains(names, making)) {
            if (options.device.sh.empty()) return enters(std::exchange(making, {}));
            remembers(std::exchange(making, {}));    // (the terminal that made it goes into it by itself)
        }
        if (!making.empty() && options.device.sh.empty()) return;
        if (names.empty()) {
            if (!tried && !settled && (open.empty() || installing)) creates(std::string(kEdition));
            return;
        }
        if (!std::exchange(settled, true) && (open.empty() || installing)) enters(preferred(names));
        asks_to_float();  // over the terminal there is now
    }
    // A terminal of a system, by a program run in it: nothing is said on the way in but the welcome.
    [[nodiscard]] std::vector<std::string> enter_words(const std::string& system) {
        return luban_words({"run", "--in", "system:" + system, "--", "sh", "-c", std::string(kEnter), "sh", welcome(system, true), welcome(system, false)});
    }
    // The welcome, as printf reads it (one %s: the system's own name): Mui as she is coloured, the system beside her,
    // and the two commands a newcomer asks for.
    [[nodiscard]] std::string welcome(const std::string& system, bool beside_her) {
        const auto strong = [](std::string_view words) { return std::format("\x1b[1;38;2;129;140;248m{}\x1b[0m", words); };
        const auto quiet = [](std::string_view words) { return std::format("\x1b[2m{}\x1b[0m", words); };
        const std::vector<std::string> words{
            strong("Luban OS"),
            system + quiet(" · %s"),
            "",
            quiet(omui::translate("os.welcome_install", Value{})) + "  xlings install …",
            quiet(omui::translate("os.welcome_leave", Value{})) + "  exit",
        };
        std::string out = "\r\n";
        if (beside_her) {
            const auto her = avatar_blocks(Face::resting, dark.peek().as_bool(), colouring.peek().as_string());
            for (std::size_t i = 0; i < her.size(); ++i)
                out += her[i] + "  " + (i >= 1 && i <= words.size() ? words[i - 1] : std::string{}) + "\r\n";
        } else {
            for (const auto& line : words) out += " " + line + "\r\n";
        }
        return out + "\r\n";
    }
    void remembers(const std::string& system) {
        keeps("system", system);
        last_system = system;
    }
    void enters(std::string system) {
        remembers(system);
        open_terminal(std::move(system));
    }
    // A system of an edition, made and entered in a terminal, where what luban says and asks is read and answered.
    void creates(const std::string& edition) {
        if (options.device.luban.empty()) return;
        // A name no system has: of those luban listed, and of those gone into or being made since.
        const auto taken = [this](const std::string& name) {
            return std::ranges::any_of(runtime->model("systems").rows(), [&](const Row& row) { return text_of(row.fields, "name") == name; })
                || std::ranges::any_of(open, [&](const auto& each) { return each->system == name && each->terminal && !each->terminal->ended(); });
        };
        std::string name = "main";
        for (int i = 2; taken(name); ++i) name = std::format("main{}", i);
        const auto words = luban_words({"new", name, "--edition", edition});
        settled = tried = true;
        go("");
        making = name;
        if (options.device.sh.empty()) {
            open_terminal("", words);
            return;
        }
        prepares_then(name, joined(words) + " && exec " + joined(enter_words(name)));
    }
    [[nodiscard]] static std::string joined(const std::vector<std::string>& command) {
        std::string out;
        for (const auto& word : command) out += (out.empty() ? "" : " ") + shell_word(word);
        return out;
    }
    // A terminal of `system` in which what must be done before luban can be run is done, then `then`; the client is
    // begun once it can be. What takes time is seen, in one place.
    void prepares_then(const std::string& system, const std::string& then) {
        auto argv = options.device.sh;
        argv.push_back((usable() ? std::string{} : options.device.prepare) + then);
        settled = true;
        open_terminal(system, std::move(argv));
        await();
    }
    // Whether luban can be run: it is here, and what has to be done first is done.
    [[nodiscard]] bool usable() const {
        std::error_code ignored;
        const bool waits = !options.device.prepare.empty() || !options.device.install.empty();
        return !options.device.luban.empty() && (!waits || std::filesystem::exists(options.device.ready, ignored));
    }
    void begin() {
        if (client || !usable()) return;
        client = std::make_unique<Client>(options.device.luban, options.device.environment, posts());
        reads_all();
        client->watch([this] { reads_changes(); });
        shows();
    }
    // Begun once it can be: a phone's first start unpacks luban in its first terminal.
    void await() {
        if (client || !runtime || options.device.luban.empty()) return;
        if (usable()) return begin();
        runtime->after(omui::seconds(1), [this] { await(); });
    }
    // The avatar's picture: what there is to say.
    void looks_like() {
        const bool waits = banner.peek().get("question")->as_int() > 0;
        const Face now = !usable() ? Face::asleep : waits ? Face::looking : glad ? Face::glad : Face::resting;
        face.set(Value(std::string(face_name(now))));
    }
    void reads(std::vector<std::string> words, omui::Value Facts::* into) {
        if (!client) return;
        client->ask(std::move(words), [this, into](const Answer& answer) {
            if (into == &Facts::systems) refused = !answer.refused() ? std::string{} : answer.why.empty() ? std::string("luban did not answer") : answer.why;
            if (answer.refused()) {
                if (into == &Facts::systems) shows(), turned.set(turned.peek() + 1);
                return;
            }
            facts.*into = answer.data;
            shows();
        });
    }
    void reads_all() {
        reads({"--version"}, &Facts::version);
        reads({"setup", "--check"}, &Facts::setup);
        reads_changes();
    }
    void reads_changes() {
        reads({"ls"}, &Facts::systems);
        reads({"ps"}, &Facts::runs);
        reads({"agent"}, &Facts::agents);
        reads({"may"}, &Facts::may);
        if (!chosen.empty()) reads({"history", chosen}, &Facts::history);
    }
    void does(std::vector<std::string> words) {
        if (!client) return;
        client->ask(std::move(words), [this](const Answer& answer) {
            if (answer.refused()) trouble(answer.why.empty() ? "luban refused" : answer.why);
            reads_changes();
        });
    }
    // The pages that take the whole window: what is read at length, or decided with care.
    [[nodiscard]] static bool whole(std::string_view page_of) { return page_of == "system" || page_of == "grants" || page_of == "machine"; }
    // The card for the page it shows: in the middle and as tall as what it says, or the whole window.
    void sizes_card() {
        const auto shown = std::string(page.peek().as_string());
        const bool all = whole(shown);
        Value size;
        size.set("width", static_cast<double>(all ? wide - 12 : std::min(kCard, wide - 24)));
        if (all) size.set("height", static_cast<double>(high - 12));
        else size.set("height", std::string("auto"));
        size.set("content", static_cast<double>(all ? high : std::max(200.0f, high - 160)));
        card_size.set(std::move(size));
    }
    void turns_card(std::string to) {
        const bool open = !to.empty();
        page.set(Value(std::move(to)));
        carded.set(Value(open));
    }
    // The card's page; none closes it.
    void go(std::string_view to) {
        closes_panel();
        std::string named;
        if (to == "home") named = "Luban OS";
        else if (to == "system") named = chosen;
        else if (to == "agents") named = omui::translate("os.agents", Value{});
        else if (to == "settings") reads_package_source(), named = omui::translate("os.settings", Value{});
        else if (to == "grants") named = omui::translate("os.permissions", Value{});
        else if (to == "machine") named = omui::translate("os.machine", Value{});
        else if (to == "question") named = omui::translate("os.permissions", Value{});
        else if (to == "welcome") named = omui::translate("os.new_system", Value{});
        else if (to == "floating") named = omui::translate("os.floating", Value{});
        title.set(Value(std::move(named)));
        inner.set(Value(!to.empty() && to != "home" && to != "question" && to != "welcome" && to != "floating"));
        turns_card(std::string(to));
        sizes_card();
        if (!to.empty()) reads_changes();
    }
    void back() {
        const auto now = std::string(page.peek().as_string());
        go(now == "grants" || now == "machine" ? "settings" : now == "system" || now == "agents" || now == "settings" ? "home" : "");
    }
    void asks_about(std::int64_t number) {
        for (const auto& row : question_rows(facts.may, now_seconds()))
            if (int_of(row.fields, "question") == number) {
                question.set(row.fields);
                return go("question");
            }
    }
    void answers(std::int64_t number, std::string_view answer) {
        closes_panel();
        does(answer_words(number, answer));
        if (page.peek().as_string() == "question") go("");
        if (answer == "deny" || !runtime) return;
        glad = true;
        looks_like();
        runtime->after(kGladFor, [this] {
            glad = false;
            looks_like();
        });
    }
    void appears(std::string_view as) {
        if (as != "light" && as != "dark" && as != "system") return;
        look.set(Value(std::string(as)));
        if (!runtime) return;
        if (as == "system") runtime->set_theme_by_preference([](bool preferred) { return brand_theme(preferred); });
        else runtime->set_theme(brand_theme(as == "dark"));
        dresses_bar();
    }
    // The title bar's colours and the shown tab's, in the appearance chosen.
    void dresses_bar() {
        if (const auto as = look.peek().as_string(); as == "system") {
            runtime->set_scope_by_preference("bar", [](bool preferred) { return bar_theme(preferred); });
            runtime->set_scope_by_preference("tab", [](bool preferred) { return shown_tab_theme(preferred); });
            runtime->set_scope_by_preference("tab_close", [](bool preferred) { return shown_close_theme(preferred); });
            runtime->set_scope_by_preference("bar_close", [](bool preferred) { return bar_close_theme(preferred); });
        } else {
            runtime->set_scope("bar", bar_theme(as == "dark"));
            runtime->set_scope("tab", shown_tab_theme(as == "dark"));
            runtime->set_scope("tab_close", shown_close_theme(as == "dark"));
            runtime->set_scope("bar_close", bar_close_theme(as == "dark"));
        }
    }
    // Where packages come from: what the file says, which the first start writes.
    void reads_package_source() {
        std::string said;
        if (std::ifstream file{options.device.package_source}; !options.device.package_source.empty() && file) std::getline(file, said);
        package_source.set(Value(std::move(said)));
    }
    void fetches_from(const std::string& from) {
        if ((from != "CN" && from != "GLOBAL") || options.device.chooses_package_source.empty() || !client) return reads_package_source();
        package_source.set(Value(from));
        auto words = options.device.chooses_package_source;
        words.push_back(from);
        client->ask(std::move(words), [this, from](const Answer& answer) {
            if (answer.ran && answer.status == 0) std::ofstream(options.device.package_source) << from << '\n';
            else trouble(answer.why.empty() ? std::format("xlings config --mirror {}: exit {}", from, answer.status) : answer.why);
            reads_package_source();
        });
    }
    void styles_window(std::string_view as) {
        if (as != "unified" && as != "system") return;
        window_style.set(Value(std::string(as)));
        frame_controls.set(as == "system" ? omui::WindowFrameControls::system : omui::WindowFrameControls::end);
        frame_look.set(as == "system" ? omui::WindowFrameLook::system : omui::WindowFrameLook::standard);
    }
    void keeps(std::string_view what, std::string_view value) {
        if (!options.kept) return;
        std::error_code ignored;
        std::filesystem::create_directories(*options.kept, ignored);
        std::ofstream(*options.kept / what) << value << '\n';
    }
    [[nodiscard]] std::string read_kept(std::string_view what) const {
        std::string value;
        if (options.kept)
            if (std::ifstream file{*options.kept / what}; file) std::getline(file, value);
        return value;
    }
    void drawn(bool is_dark) {
        if (dark.peek().as_bool() == is_dark) return;
        dark.set(Value(is_dark));
        for (auto& each : open)
            if (each->terminal) each->terminal->recolour(Palette::of(is_dark));
        for (auto& each : aside)
            if (each.one->terminal) each.one->terminal->recolour(Palette::of(is_dark));
        stays_afloat();
    }
    void choose(std::string name) {
        chosen = std::move(name);
        facts.history = Value{};
        shows();
        if (chosen.empty()) return;
        go("system");
        reads({"history", chosen}, &Facts::history);
    }

    // ── the views ──
    void verbs() {
        const auto verb = [&](std::string name, std::string summary, omui::Effect effect, std::vector<std::pair<std::string, std::string>> args, bool person, std::function<void(const Value&)> does_it) {
            omui::VerbDesc what{.name = std::move(name), .summary = std::move(summary), .effect = effect, .answer = effect == omui::Effect::reversible || effect == omui::Effect::read ? "" : "what luban answered",
                                .args = std::move(args), .person = person};
            if (const auto added = runtime->verbs().add(std::move(what), [does_it = std::move(does_it)](const Value& given) -> omui::VerbResult { return does_it(given), Value{}; }); !added) trouble(added.error().text());
        };
        using enum omui::Effect;
        verb("os.window_style", "Choose the window's buttons: unified (the same on every system) or system (as this one has them)", reversible, {{"style", "string"}}, false, [this](const Value& a) {
            styles_window(text_of(a, "style"));
            keeps("window-style", window_style.peek().as_string());
        });
        verb("os.page", "Show a page of the card (home, system, agents, settings, grants, machine, question); none closes it", reversible, {{"to", "string"}}, false, [this](const Value& a) { go(text_of(a, "to")); });
        verb("os.back", "Go one page back in the card", reversible, {}, false, [this](const Value&) { back(); });
        verb("os.colouring", "Choose how Mui is coloured", reversible, {{"name", "string"}}, false, [this](const Value& a) { coloured(text_of(a, "name")); });
        verb("os.desktop", "Keep the floating Mui over the home screen while the application is behind (a phone)", reversible, {{"on", "bool"}}, false, [this](const Value& a) {
            const auto* const on = a.get("on");
            kept_on_desktop(on && on->as_bool());
        });
        verb("os.package_source", "Choose where packages come from, on a phone: CN or GLOBAL", reversible, {{"from", "string"}}, false, [this](const Value& a) { fetches_from(text_of(a, "from")); });
        verb("os.question", "Show what waits, with every answer there is", reversible, {{"question", "number"}}, false, [this](const Value& a) { asks_about(int_of(a, "question")); });
        verb("os.appearance", "Choose how it looks: system, light or dark", reversible, {{"look", "string"}}, false, [this](const Value& a) {
            appears(text_of(a, "look"));
            keeps("look", look.peek().as_string());
        });
        verb("os.tab.new", "Open a terminal, of a system or of this machine", reversible, {{"system", "string"}}, false, [this](const Value& a) {
            closes_panel();
            if (const auto system = text_of(a, "system"); system.empty()) open_terminal("");
            else enters(system);
        });
        // A press of the + button: a terminal where one is opened by default, or, while it shows a ×, its menu put away.
        verb("os.tab.default", "Open a terminal of the system entered by default, or of this machine", reversible, {}, false, [this](const Value&) {
            if (adding.peek().as_bool()) return adding.set(Value(false));
            closes_panel();
            if (const auto home = std::string(luban.peek().get("home")->as_string()); !home.empty()) return enters(home);
            if (!options.device.shell.empty()) return open_terminal("");
            adding.set(Value(true));    // (nothing to open by default: the ways there are)
        });
        verb("os.tab.show", "Bring one terminal to the front", reversible, {{"id", "number"}}, false, [this](const Value& a) {
            closes_panel();
            front = to_focus = int_of(a, "id");
            turned.set(turned.peek() + 1);
            shows_tabs();
        });
        verb("os.tab.close", "Close a terminal; for half a minute it can be had back, then its program is ended", reversible, {{"id", "number"}}, false, [this](const Value& a) { sets_aside(int_of(a, "id")); });
        verb("os.tab.reopen", "Have back the terminal closed last, as it was", reversible, {}, false, [this](const Value&) { reopen(); });
        verb("os.key", "Press a key of the row under the terminal", external, {{"key", "string"}}, true, [this](const Value& a) {
            const auto key = text_of(a, "key");
            if (key == "ctrl" || key == "alt") {
                auto next = mods.peek();
                next.set(key, !next.get(key)->as_bool());
                mods.set(next);
            } else if (key.size() == 1) {
                typed(key);
            } else {
                pressed(key, false, false, false);
            }
        });
        verb("os.system.choose", "Look at one system", reversible, {{"name", "string"}}, false, [this](const Value& a) { choose(text_of(a, "name")); });
        // What luban asks about, luban asks: each of these is a command in a terminal, where it is read and answered.
        verb("os.system.new", "Show the editions a system can be made of", reversible, {}, false, [this](const Value&) { go("welcome"); });
        verb("os.system.create", "Make a system of an edition and open a terminal in it", reversible, {{"edition", "string"}}, true,
             [this](const Value& a) { creates(text_of(a, "edition")); });
        verb("os.system.remove", "Remove a system: luban says what would be lost and asks", reversible, {{"name", "string"}}, false, [this](const Value& a) {
            if (usable()) open_terminal("", luban_words({"rm", text_of(a, "name")}));
        });
        verb("os.system.back", "Go back one version of a system", reversible, {{"name", "string"}}, false, [this](const Value& a) {
            if (usable()) open_terminal("", luban_words({"rollback", text_of(a, "name")}));
        });
        verb("os.run.stop", "End a run, with all it started", irreversible, {{"run", "number"}}, false, [this](const Value& a) { does({"stop", std::to_string(int_of(a, "run"))}); });
        verb("os.answer", "Answer what waits: once, 2h, always or deny", external, {{"question", "number"}, {"answer", "string"}}, true,
             [this](const Value& a) { answers(int_of(a, "question"), text_of(a, "answer")); });
        verb("os.revoke", "Take back what was let for longer", reversible, {{"word", "string"}}, true, [this](const Value& a) { does({"deny", text_of(a, "word")}); });
    }
    omui::viewdoc::View* view(std::string_view name) {
        if (const auto found = views.find(std::string(name)); found != views.end()) return found->second.get();
        const auto file = std::format("{}.ts", name);
        const auto source = std::ranges::find(view_files, std::string_view(file), [](const auto& each) { return each.first; });
        if (source == view_files.end()) return trouble(std::format("{}: no such view", file)), nullptr;
        auto data = mlibs::ts::evaluate_source(source->second, "ui/" + file, omui::lang::ts::view_options());
        if (!data) return trouble(data.error().text()), nullptr;
        omui::viewdoc::LoadOptions load;
        load.file = "ui/" + file;
        load.provide = [this](std::string_view wanted) -> std::optional<omui::Signal<Value>> {
            const std::map<std::string_view, omui::Signal<Value>> given{{"page", page}, {"carded", carded}, {"title", title}, {"inner", inner}, {"card_size", card_size}, {"touch", touch}, {"narrow", narrow}, {"look", look}, {"banner", banner},
                                                                        {"question", question}, {"mods", mods}, {"chosen", chosen_one}, {"luban", luban}, {"panel_width", panel_width},
                                                                        {"on_desktop", on_desktop}, {"phone", phone}, {"package_source", package_source}, {"window_style", window_style},
                                                                        {"reopens", reopens}, {"adding", adding}, {"bar_room", omui::window().bar_room}};
            const auto found = given.find(wanted);
            return found == given.end() ? std::nullopt : std::optional{found->second};
        };
        auto loaded = omui::viewdoc::View::load(*runtime, data->json, std::move(load));
        if (!loaded) {
            for (const auto& each : loaded.error()) trouble(each.text("ui/" + file));
            return nullptr;
        }
        auto& kept = views[std::string(name)];
        kept = std::make_unique<omui::viewdoc::View>(std::move(*loaded));
        if (name == "home") kept->slot("avatar", pictured(64));
        if (name == "bar") kept->slot("avatar", headed(24, true));    // (the bar is deep in either appearance)
        if (name == "bar") kept->slot("plus", turning_plus());
        if (name == "settings") kept->slot("colours", swatches());
        if (name == "float") kept->slot("colours", swatches(floating.get()));
        return kept.get();
    }
    // The + of the title bar, turned into a × while its menu is open.
    Element turning_plus() {
        omui::IconOptions with;
        with.id = "top.new.icon", with.name = "plus", with.color = "text_muted", with.size = 16.0f;
        auto plus = omui::icon(std::move(with));
        plus.prop("rotation", omui::Source{{}, [this] { return Value(adding.get().as_bool() ? 45.0 : 0.0); }, {}});
        if (const auto turns = omui::Transition::token("motion.normal")) plus.transitions.emplace_back("rotation", *turns);
        return plus;
    }
    // Mui's head at `size`; `deep`: on a deep ground, where her night colours are the ones that stand out.
    Element headed(float size, bool deep = false) {
        return omui::dynamic([this, size, deep]() -> std::vector<Element> {
            return {avatar_head(size, face_of(face.get().as_string()), deep || dark.get().as_bool(), colouring.get().as_string())};
        });
    }
    void coloured(std::string name) {
        if (!std::ranges::contains(colourings(), std::string_view(name))) return;
        keeps("colouring", name);
        colouring.set(Value(std::move(name)));
        stays_afloat();
    }
    // The round a phone keeps over other applications while this one is behind, as she is now; none where the person
    // turned it off. (The platform shows it only where they let it.)
    void stays_afloat() {
        if (!options.device.phone || !runtime) return;
        if (!on_desktop.peek().as_bool()) return floats(std::nullopt);
        floats(Afloat{.face = [this] { return afloat_face(); },
                      .card = [this](omui::Runtime& on, omui::Point round) { return opens_afloat(on, round); },
                      .room = {320, 240},
                      .theme = brand_theme(dark.peek().as_bool())});
    }
    // Her settings in a window over other applications, the round in it at `round`: the application's floating Mui,
    // alone there.
    Opened opens_afloat(omui::Runtime& on, omui::Point round) {
        auto her = std::make_shared<Floating>(on, [] { return omui::Rect{}; });
        her->stands_at(on.size(), round);
        auto* const there = her.get();  // (the views are the runtime's, which outlives what holds `her`)
        on.mount("overlay", omui::stack({.id = "over", .width = on.size().width, .height = on.size().height},
                                        her->elements(headed(32), [] { return omui::box({.id = "nothing"}); },
                                                      [this, there] { return afloat_card(*there); })));
        return Opened{.open = [her] { return her->open(); }, .put_away = [her] { her->close(); }};
    }
    Element afloat_face() {
        const std::string now(face.peek().as_string()), taken(colouring.peek().as_string());
        // The same translucent ground as the floating Mui within the application. (What lies under a window over other
        // applications is not read, so there is nothing to frost.)
        return omui::stack({.id = "afloat", .width = Floating::kSize, .height = Floating::kSize, .justify = "center", .align = "center",
                            .background = "glass", .border_color = "glass_edge", .border_width = 1.0f, .radius = Floating::kSize / 2, .shadow = "md"},
                           {avatar_head(32, face_of(now), dark.peek().as_bool(), taken)});
    }
    // The card over other applications; she is the round beside it.
    Element afloat_card(Floating& her) {
        omui::ButtonOptions away;
        away.id = "afloat.off";
        away.text = omui::translate("os.floating_off", Value{});
        away.variant = omui::ButtonVariant::ghost;
        away.on_activated = [this] { kept_on_desktop(false); };
        return omui::column({.id = "afloat.all", .width = 288.0f, .padding = omui::Edges(12), .gap = 10},
                            {omui::text({.id = "afloat.title", .text = std::string("Mui"), .style = "label"}), swatches(&her), omui::button(std::move(away))});
    }
    // Whether she stays over the home screen: kept, and where the person has not let it be, they are asked where they
    // say so.
    void kept_on_desktop(bool on) {
        on_desktop.set(Value(on));
        keeps("floating-desktop", on ? "on" : "off");
        keeps("floating-asked", "yes");
        if (on && options.device.phone && !may_float()) allow_floating();
        if (page.peek().as_string() == "floating") go("");
        stays_afloat();
    }
    // Asked once, after the first system is there, where she is to stay and may not yet.
    void asks_to_float() {
        if (!options.device.phone || !on_desktop.peek().as_bool() || !page.peek().as_string().empty() || may_float() || !read_kept("floating-asked").empty()) return;
        keeps("floating-asked", "yes");
        go("floating");
    }
    // Mui in each colouring, the chosen one marked: a press takes it.
    Element swatches(const Floating* her = nullptr) {
        return omui::dynamic([this, her]() -> std::vector<Element> {
            (void)colouring.get(), (void)dark.get();
            return {swatch_row(her)};
        });
    }
    Element swatch_row(const Floating* her = nullptr) {
            const auto taken = std::string(colouring.peek().as_string());
            const bool night = dark.peek().as_bool();
            std::vector<Element> all;
            for (const auto name : colourings()) {
                omui::ToolButtonOptions with;
                with.id = std::format("colour.{}", name);
                with.label = omui::translate(std::format("os.colour_{}", name), Value{});
                with.width = 36.0f;
                with.height = 36.0f;
                with.selected = taken == name;
                with.on_activated = [this, name] { coloured(std::string(name)); };
                auto one = omui::tool_button(std::move(with), {avatar_head(32, Face::resting, night, name)});
                if (her) her->thrown(one, all.size(), colourings().size());
                all.push_back(std::move(one));
            }
            // In a card the row is spread over its width; on a page it starts where the words do.
            return omui::row({.id = "colours", .gap = 2, .justify = her ? "space_between" : "start", .wrap = "wrap"}, std::move(all));
    }
    void closes_panel() {
        if (floating) floating->close();
    }
    // What the floating button shows: the avatar, and a mark while something waits for the person.
    Element floating_face() {
        return omui::dynamic([this]() -> std::vector<Element> {
            std::vector<Element> parts{headed(32)};
            if (banner.get().get("question")->as_int() > 0) {
                auto mark = omui::box({.id = "mui.mark", .width = 12, .height = 12, .background = "warning", .border_color = "surface", .border_width = 2, .radius = 6});
                mark.prop("position", omui::Source(Value(std::string("absolute")))).prop("left", omui::Source(Value(32.0))).prop("top", omui::Source(Value(1.0)));
                parts.push_back(std::move(mark));
            }
            return parts;
        });
    }
    // The avatar at a size, another when what there is to say or the appearance is.
    Element pictured(float size) {
        return omui::dynamic([this, size]() -> std::vector<Element> {
            return {avatar(size, face_of(face.get().as_string()), dark.get().as_bool(), colouring.get().as_string())};
        });
    }
    std::vector<Element> one(std::string_view name) {
        auto* const loaded = view(name);
        return loaded ? std::vector<Element>{loaded->element()} : std::vector<Element>{};
    }
    Element screen() {
        return omui::dynamic([this]() -> std::vector<Element> {
            (void)turned.get();
            auto* const open_one = in_front();
            if (!open_one) {
                const auto& about = luban.get();
                // No system to be in yet: which to make is asked. (What luban has not said is not asked about.)
                const bool none = about.get("systems")->as_int() == 0;
                const bool silent = !about.get("refused")->as_string().empty();
                if (!usable() || silent || (about.get("known")->as_bool() && none))
                    return {omui::scroll({.id = "screen.welcome", .width = kWhole, .height = kWhole}, one("welcome"))};
                if (!about.get("known")->as_bool()) return {};
                return {omui::column({.id = "screen.none", .width = kWhole, .height = kWhole, .justify = "center", .align = "center"},
                                     {omui::button({.id = "screen.new", .text = omui::translate("os.new_terminal", Value{}), .variant = omui::ButtonVariant::primary,
                                                    .on_activated = [this] { enters(std::string(luban.peek().get("home")->as_string())); }})})};
            }
            const auto source = open_one->terminal ? open_one->terminal->source() : std::static_pointer_cast<const omui::cells::Source>(open_one->shown);
            omui::TextGridOptions with;
            with.id = std::format("screen.{}", open_one->id);
            with.label = omui::translate("os.terminal", Value{});
            with.takes_input = true;
            with.grow = 1;
            with.revision = open_one->changes;
            with.on_resized = [this](int columns, int rows) {
                size = {static_cast<std::uint16_t>(std::clamp(columns, 2, 1000)), static_cast<std::uint16_t>(std::clamp(rows, 1, 1000))};
                for (auto& each : open)
                    if (each->terminal) each->terminal->resize(size);
                // Just shown, it is written to at once (not on a phone, where that raises the keyboard).
                if (to_focus == front && !options.touch) {
                    to_focus = 0;
                    runtime->queue().post([this] {
                        if (const auto node = screen_node(); runtime->valid(node)) runtime->focus(node);
                    });
                }
            };
            with.on_key = [this](std::string key, std::string kind, std::vector<std::string> held, bool, bool writes) {
                if (kind != "down" || writes) return;
                const auto has = [&](std::string_view mod) { return std::ranges::contains(held, mod); };
                // Ctrl+C with something chosen copies it (as Windows' terminal does); else it is the program's.
                if ((key == "c" || key == "C") && has("ctrl") && !has("shift") && selected.peek()) {
                    does_to_screen("copy");
                    does_to_screen("select_none");
                    return;
                }
                pressed(key, has("shift"), has("ctrl"), has("alt"));
            };
            with.on_chosen = [this](bool any) { selected.set(any); };
            with.on_typed = [this](std::string text) { typed(text); };
            with.on_pasted = [this](std::string text) {
                if (auto* const now = in_front(); now && now->terminal) now->terminal->paste(text);
            };
            const auto does = [this](std::string_view action) { return [this, action] { does_to_screen(action); }; };
            // Touched, not typed at: no keys are named.
            const auto key_hint = [this](std::string_view keys) { return std::string(options.touch ? std::string_view{} : keys); };
            return {omui::text_grid(std::move(with), source),
                    omui::context_menu({.id = "screen.menu", .label = omui::translate("os.terminal", Value{})},
                                       {omui::menu_item({.id = "screen.copy", .disabled = omui::computed([this] { return !selected.get(); }), .shortcut = key_hint("Ctrl+Shift+C"),
                                                         .text = omui::translate("os.copy", Value{}), .on_activated = does("copy")}),
                                        omui::menu_item({.id = "screen.paste", .shortcut = key_hint("Ctrl+Shift+V"), .text = omui::translate("os.paste", Value{}), .on_activated = does("paste")}),
                                        omui::menu_item({.id = "screen.all", .text = omui::translate("os.select_all", Value{}), .on_activated = does("select_all")})})};
        });
    }
    omui::NodeId screen_node() const { return runtime ? runtime->find(std::format("main/shell/terminal/screen.{}", front)) : omui::NodeId{}; }
    void does_to_screen(std::string_view action) {
        if (const auto node = screen_node(); runtime && runtime->valid(node)) (void)runtime->perform(node, action, Value{});
    }
    Element bar() {
        auto* const loaded = view("bar");
        return loaded ? loaded->element() : omui::text({.id = "broken.bar", .text = troubles.empty() ? std::string("the bar does not read") : troubles.front()});
    }
    Element root() {
        auto* const shell = view("shell");
        auto* const card = view("card");
        if (!shell || !card) return omui::text({.id = "broken", .text = troubles.empty() ? std::string("the interface does not read") : troubles.front()});
        shell->slot("screen", omui::column({.id = "terminal", .width = kWhole, .min_height = 0.0f, .padding = omui::Edges(8), .grow = 1.0f}, {screen()}));
        // The keys a phone lacks, under a terminal (none: nothing to type into).
        shell->slot("keys", omui::dynamic([this] {
            (void)turned.get();
            return touch.get().as_bool() && in_front() ? one("keys") : std::vector<Element>{};
        }));
        card->slot("page", omui::dynamic([this]() -> std::vector<Element> {
            const auto shown = std::string(page.get().as_string());
            return shown.empty() ? std::vector<Element>{} : one(shown);
        }));
        Element measure;
        measure.id = "measure";
        measure.type = &omui::component_type<Measured>();
        measure.prop("width", omui::Source(Value(std::string("100%")))).prop("height", omui::Source(Value(std::string("100%")))).prop("pointer_events", omui::Source(Value(std::string("none"))));
        measure.on("measured", [this](const Value& said) {
                           if (const auto* const width = said.get("width")) {
                               const auto now = width->as_double();
                               narrow.set(Value(now < kNarrowBelow));
                               wide = static_cast<float>(now), high = static_cast<float>(said.get("height")->as_double());
                               sizes_card();
                               shows_tabs();
                               panel_width.set(Value(std::min<double>(340, now - 40)));
                               if (floating)
                                   floating->room({static_cast<float>(said.get("x")->as_double()), static_cast<float>(said.get("y")->as_double()),
                                                   static_cast<float>(now), static_cast<float>(said.get("height")->as_double())},
                                                  kKeys);
                           }
                           if (const auto* const is = said.get("dark")) drawn(is->as_bool());
                       });
        // The slot's margin keeps it under the title bar and inside a frame's shadow: it takes what is left, never
        // 100% of the window.
        std::vector<Element> parts{shell->element(), std::move(measure)};
        if (floating) {
            auto* const panel = view("panel");
            auto* const settings = view("float");
            if (panel && settings)
                std::ranges::move(floating->elements(floating_face(), [panel] { return panel->element(); }, [settings] { return settings->element(); }),
                                  std::back_inserter(parts));
        }
        parts.push_back(card->element());
        return omui::stack({.id = "app", .min_width = 0.0f, .min_height = 0.0f, .align_self = "stretch", .grow = 1.0f}, std::move(parts));
    }
    void starts(omui::Runtime& on) {
        runtime = &on;
        touch.set(Value(options.touch));
        phone.set(Value(options.device.phone));
        if (options.touch)
            floating = std::make_unique<Floating>(on, [this] { return runtime->drawn_bounds(runtime->find("main/mui.home/mui")); });
        appears(read_kept("look"));
        dresses_bar();
        styles_window(read_kept("window-style"));
        if (const auto kept = read_kept("colouring"); !kept.empty()) coloured(kept);
        on_desktop.set(Value(read_kept("floating-desktop") != "off"));
        follows_network();
        stays_afloat();
        last_system = read_kept("system");
        for (const auto name : {"tabs", "systems", "other_systems", "runs", "generations", "agents", "questions", "grants", "abilities"}) (void)on.model(name);
        verbs();
        shows();
        begin();
        // There was a system, and something is to be done again before luban can be run (another package): that is
        // done in a terminal, which goes into the system — not a question of which to make.
        // A first start where something is to be done before luban runs: the same terminal does it, and makes the
        // system — nothing is asked.
        if (options.programs && !usable() && !options.device.install.empty()) {
            installing = true;    // (what runs in this terminal does not make the start any less a first one)
            open_terminal("", options.device.install);
            await();
        } else if (options.programs && !usable() && !options.device.luban.empty() && !options.device.sh.empty()) {
            if (!last_system.empty()) prepares_then(last_system, "exec " + joined(enter_words(last_system)));
            else creates(std::string(kEdition));
        }
        shows_tabs();
    }
    void ends() {
        if (options.device.phone) floats(std::nullopt);
        floating.reset();
        client.reset();
        aside.clear();    // (their sessions post to the queue: ended while it is there)
        open.clear();
        views.clear();
        runtime = nullptr;
    }
};

App::App(Options options) {
    options.touch = options.touch || options.device.phone;
    state_ = std::make_unique<State>(std::move(options));
}
App::~App() = default;

omui::AppSpec App::spec() {
    omui::AppSpec out;
    out.id = "org.luban.os";
    out.title = "Luban OS";
    // An agent asks for what the verbs offer; it does not type. What is typed here reaches a shell, where one could let
    // itself through; `--agent-input` turns it on for a run.
    out.agent_input = false;
    out.size = {1180, 760};
    out.theme = brand_theme(false);
    out.dark_theme = brand_theme(true);
    out.view = [state = state_.get()] { return state->root(); };
    // The window's title bar is the system's status bar (headless, the first row). A phone has none: the terminal fills
    // it, and what the bar would say drops from a floating Mui.
    if (!state_->options.touch) {
        out.bar = [state = state_.get()] { return state->bar(); };
        out.frame.title_bar = 40;
        out.frame.controls = state_->frame_controls;
        out.frame.look = state_->frame_look;
        out.frame.corners = omui::WindowFrameCorners::top;
        out.transparent_frame = true;
    }
    out.setup = [state = state_.get()](omui::Runtime& runtime) { state->starts(runtime); };
    out.teardown = [state = state_.get()](omui::Runtime&) { state->ends(); };
    for (const auto& [file, text] : words_files) out.catalogs.emplace_back(std::string(file.substr(0, file.find('.'))), text);
    return out;
}

void App::told(const Facts& facts, std::string_view chosen) {
    state_->facts = facts;
    state_->chosen = std::string(chosen);
    state_->shows();
}
void App::go(std::string_view page) { state_->go(page); }
Face App::face() const { return face_of(state_->face.peek().as_string()); }
std::string App::welcome(std::string_view system, bool beside_her) { return state_->welcome(std::string(system), beside_her); }
void App::shows(std::string_view title, std::string_view system, std::string_view bytes) {
    auto one = std::make_unique<State::Open>();
    one->id = ++state_->made;
    one->system = std::string(system);
    one->called = std::string(title);
    one->shown = std::make_shared<omui::cells::Lines>(100);
    for (const auto line : std::views::split(bytes, '\n')) one->shown->add(std::string_view(line.begin(), line.end()));
    state_->front = one->id;
    state_->open.push_back(std::move(one));
    state_->turned.set(state_->turned.peek() + 1);
    state_->shows_tabs();
}
std::size_t App::terminals() const { return state_->open.size(); }
std::string App::screen() const {
    const auto* const one = const_cast<State&>(*state_).in_front();
    return one && one->terminal ? one->terminal->text() : std::string{};
}
const std::vector<std::string>& App::troubles() const { return state_->troubles; }

}  // namespace luban::os
