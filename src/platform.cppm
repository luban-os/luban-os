// What differs with where the application runs: how `luban` is started, what must be done before it can be, and what
// this machine's own terminal is. Each row of targets gives its own `this_device` (src/platform/).
export module luban.os:platform;

import std;
import omui;

export namespace luban::os {

struct Device {
    std::vector<std::string>                                          luban;    // the command that is `luban`; none: not here
    std::vector<std::string>                                          shell;    // a terminal of this machine, outside Luban; none: a phone
    std::vector<std::pair<std::string, std::optional<std::string>>>   environment;  // what every program it starts is given
    std::string                                                       prepare;  // shell lines before `luban` can be used; none: ready
    std::filesystem::path                                             ready;    // there once `prepare` has run
    std::vector<std::string>                                          sh;       // what runs `prepare`
    std::vector<std::string>                                          install;  // without `sh`: what runs in a terminal first
    // Where a system's terminal is started: a directory of its own, empty — luban takes where it is started as the
    // project it is given, and one that holds luban's own files is refused with a notice. None: the home.
    std::filesystem::path                                             work;
    bool                                                              phone { false };
    // Where packages come from, on a machine this application sets up: the file that keeps the choice, and the words of
    // luban that make it, `CN` or `GLOBAL` after them. None: it is the machine's own affair.
    std::filesystem::path                                             package_source;
    std::vector<std::string>                                          chooses_package_source;
};

[[nodiscard]] Device this_device();

// An ok image's system makes no pseudo-terminal: the openhal-terminal beside it (in `beside`) does, on a router of this
// process's own. Elsewhere there is nothing to do.
void offers_terminals(const std::filesystem::path& beside);

// A card mounted in a window over other applications: whether it is still open, and putting it away.
struct Opened {
    std::function<bool()> open;
    std::function<void()> put_away;
};
// A round over other applications while this one is behind, a phone's: what it shows, and what a hold of it opens in a
// window of its own about it.
struct Afloat {
    std::function<omui::Element()>                              face;
    std::function<Opened(omui::Runtime& on, omui::Point round)> card;  // mounted in `on`, the round's top left at `round`
    omui::Size                                                  room;  // the card's window, the round in it
    omui::Theme                                                 theme;
};
// Kept over the others from now on; none: no longer. (A computer keeps none.)
void floats(std::optional<Afloat> wanted);
[[nodiscard]] const std::optional<Afloat>& afloating();  // what was last asked for
// The person lets it be shown over others; `allow_floating` opens where they say so.
[[nodiscard]] bool may_float();
void               allow_floating();
// Where a program looks names up is kept as the network is (a phone's changes under it).
void follows_network();

// What a computer's build and package carry beside the application, taken into `device` where the machine has none of its
// own: a `luban` (luban/bin/luban), and an xlings (xlings/bin/xlings), installed first where `home` has none — systems are
// made of its packages.
void carries(Device& device, const std::filesystem::path& beside, const std::filesystem::path& home);

// A word as a shell reads it back.
[[nodiscard]] std::string shell_word(std::string_view word);
// Shell lines that run `body` in one terminal at a time (a lock directory `lock`, kept by a process that lives): what
// prepares this machine is not done twice over.
[[nodiscard]] std::string one_at_a_time(const std::filesystem::path& lock, std::string_view body);
// The person's home directory, as the environment says it (`HOME`, on Windows `USERPROFILE`); empty where it does not.
[[nodiscard]] std::string home_directory();

}  // namespace luban::os
