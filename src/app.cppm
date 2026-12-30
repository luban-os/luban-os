// The application: the interface's views (ui/*.ts) given what luban answered and the terminals that are open.
export module luban.os:app;

import std;
import omui;
import :client;
import :terminal;
import :avatar;
import :floating;
export import :platform;
export import :view_files;
export import :words_files;

export namespace luban::os {

// What luban answered, as it was: each the `--json` of one command.
struct Facts {
    omui::Value version;    // --version
    omui::Value setup;      // setup --check
    omui::Value systems;    // ls
    omui::Value runs;       // ps
    omui::Value agents;     // agent
    omui::Value may;        // may
    omui::Value history;    // history NAME, of the system chosen
};

struct Options {
    Device                               device;             // how luban is started here, and this machine's own shell
    bool                                 touch { false };    // a phone's shape: no title bar, Mui floating, a row of keys
    bool                                 programs { true };  // terminals start programs
    std::optional<std::filesystem::path> kept;               // the directory choices are kept in: appearance, system
};

class App {
public:
    explicit App(Options options);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    [[nodiscard]] omui::AppSpec spec();

    // Facts given instead of asked, a system chosen among them, and a page of the sheet (none: the sheet is closed):
    // what a test and a picture show.
    void told(const Facts& facts, std::string_view chosen = {});
    void go(std::string_view page);
    // The picture of the avatar now.
    [[nodiscard]] Face face() const;
    // A terminal that shows what it is given instead of a program's: for a picture.
    void shows(std::string_view title, std::string_view system, std::string_view bytes);
    // What a new terminal of `system` says first: the format its shell is given (one %s, the system's own name), with
    // Mui beside the words or, where the terminal is narrow, without her.
    [[nodiscard]] std::string welcome(std::string_view system, bool beside_her = true);

    [[nodiscard]] std::size_t terminals() const;
    // What the terminal in front says, a row a line.
    [[nodiscard]] std::string screen() const;
    [[nodiscard]] const std::vector<std::string>& troubles() const;

    struct State;

private:
    std::unique_ptr<State> state_;
};

// The shell a terminal of this machine starts: the person's, or the system's.
std::vector<std::string> machine_shell();

}  // namespace luban::os
