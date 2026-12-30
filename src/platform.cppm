// What differs with where the application runs: how `luban` is started, what must be done before it can be, and what
// this machine's own terminal is. Each row of targets gives its own `this_device` (src/platform/).
export module luban.os:platform;

import std;

export namespace luban::os {

struct Device {
    std::vector<std::string>                                          luban;    // the command that is `luban`; none: not here
    std::vector<std::string>                                          shell;    // a terminal of this machine, outside Luban; none: a phone
    std::vector<std::pair<std::string, std::optional<std::string>>>   environment;  // what every program it starts is given
    std::string                                                       prepare;  // shell lines before `luban` can be used; none: ready
    std::filesystem::path                                             ready;    // there once `prepare` has run
    std::vector<std::string>                                          sh;       // what runs `prepare`
    bool                                                              phone { false };
};

[[nodiscard]] Device this_device();

// A word as a shell reads it back.
[[nodiscard]] std::string shell_word(std::string_view word);

}  // namespace luban::os
