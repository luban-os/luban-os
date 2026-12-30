// luban, asked: a command with `--json` and its one answer, and the events it is waited on for. Every call is made on a
// thread of its own and answered on the interface's.
export module luban.os:client;

import std;
import omui.core;

export namespace luban::os {

struct Answer {
    bool        ran { false };    // luban was started and ended
    int         status { -1 };
    omui::Value data;             // what it wrote; an object with `code` is a refusal
    std::string why;              // of a refusal, or why it did not run
    [[nodiscard]] bool refused() const { return !ran || data.get("code") != nullptr; }
};

// The luban of this machine: LUBAN, then PATH, then where xlings puts it. None: there is none.
std::optional<std::filesystem::path> find_luban();

class Client {
public:
    // `luban` is the command that is luban (on a phone, the runner and its image), started with `environment`.
    // Answers are given by `posts`, which hands a function to the interface's thread; it may be called from any.
    Client(std::vector<std::string> luban, std::vector<std::pair<std::string, std::optional<std::string>>> environment,
           std::function<void(std::function<void()>)> posts);
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    // `luban --json <words>`; `--version` is asked as `--version --json`.
    void ask(std::vector<std::string> words, std::function<void(const Answer&)> then);
    // `happened` after each batch of events, until the client goes.
    void watch(std::function<void()> happened);

private:
    struct State;
    std::shared_ptr<State> state_;
};

}  // namespace luban::os
