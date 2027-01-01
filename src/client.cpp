module luban.os;

import std;
import mcpplibs.os.env;
import mcpplibs.os.platform;
import mcpplibs.os.fs;
import mcpplibs.os.process;
import omui.core;

namespace luban::os {
namespace process = mcpplibs::os::process;

std::optional<std::filesystem::path> find_luban() {
    if (const auto said = mcpplibs::os::env::get("LUBAN"); said && !said->empty()) return mcpplibs::os::fs::from_utf8(*said);
    if (const auto found = mcpplibs::os::env::find_executable("luban")) return *found;
    if (const auto home = home_directory(); !home.empty()) {
        const auto there = mcpplibs::os::fs::from_utf8(home) / ".xlings" / "bin" / (mcpplibs::os::is_windows ? "luban.exe" : "luban");
        if (std::filesystem::exists(there)) return there;
    }
    return std::nullopt;
}

struct Client::State {
    std::vector<std::string>                                        command;    // that is luban
    std::vector<std::pair<std::string, std::optional<std::string>>> environment;
    std::function<void(std::function<void()>)> posts;
    std::atomic<bool>                          gone { false };
    std::mutex                                 guard;    // of what waits to be asked
    std::condition_variable                    asked;
    std::deque<std::pair<std::vector<std::string>, std::function<void(const Answer&)>>> waiting;
    std::shared_ptr<void>                      alive = std::make_shared<char>();    // while the client is
    std::jthread                               asks, watches;    // one each: what is asked is asked in turn

    process::spawn_options starting(const std::vector<std::string>& words) const {
        process::spawn_options options;
        options.program = mcpplibs::os::fs::from_utf8(command.front());
        options.args.assign(command.begin() + 1, command.end());
        options.args.append_range(words);
        options.env = environment;
        return options;
    }
    Answer run(const std::vector<std::string>& words) const {
        process::spawn_options options = starting(words);
        options.in = process::stdio::null;
        options.err = process::stdio::null;    // what a person would be told beside it: not to be parsed
        const auto ran = process::run(options);
        if (!ran) return {.ran = false, .why = ran.error().message()};
        Answer out{.ran = true, .status = ran->status.shell_code()};
        if (auto data = omui::parse_json(ran->out)) out.data = std::move(*data);
        if (const auto* const why = out.data.get("why"); why && why->list())
            for (const auto& each : *why->list())
                if (const auto* const what = each.get("what")) out.why += std::format("{}{}", out.why.empty() ? "" : "; ", what->as_string());
        return out;
    }
};

Client::Client(std::vector<std::string> luban, std::vector<std::pair<std::string, std::optional<std::string>>> environment,
               std::function<void(std::function<void()>)> posts)
    : state_{std::make_shared<State>()} {
    state_->command = std::move(luban);
    state_->environment = std::move(environment);
    state_->posts = std::move(posts);
    state_->asks = std::jthread([state = state_.get()] {
        while (true) {
            std::unique_lock held{state->guard};
            state->asked.wait(held, [state] { return state->gone || !state->waiting.empty(); });
            if (state->gone) return;
            auto [words, then] = std::move(state->waiting.front());
            state->waiting.pop_front();
            held.unlock();
            auto answer = state->run(words);
            if (state->gone) return;
            state->posts([alive = std::weak_ptr<void>(state->alive), answer = std::move(answer), then = std::move(then)] {
                if (alive.lock()) then(answer);
            });
        }
    });
}

Client::~Client() {
    {
        const std::scoped_lock held{state_->guard};
        state_->gone = true;
    }
    state_->asked.notify_all();
    state_->asks = {};
    state_->watches = {};
    state_->alive.reset();    // what was posted and not yet run is let be
}

void Client::ask(std::vector<std::string> words, std::function<void(const Answer&)> then) {
    if (words.empty() || words.front() != "--version") words.insert(words.begin(), "--json");
    else words.push_back("--json");
    {
        const std::scoped_lock held{state_->guard};
        // The same question still waiting is asked once: what happens in a burst is read once after it.
        const auto same = std::ranges::find(state_->waiting, words, [](const auto& each) { return each.first; });
        if (same != state_->waiting.end()) same->second = std::move(then);
        else state_->waiting.emplace_back(std::move(words), std::move(then));
    }
    state_->asked.notify_one();
}

void Client::watch(std::function<void()> happened) {
    state_->watches = std::jthread([state = state_.get(), happened = std::move(happened)] {
        std::int64_t last = 0;
        bool         first = true;
        while (!state->gone) {
            process::spawn_options options = state->starting({"--json", "events", "--wait", "--since", std::to_string(last)});
            options.in = process::stdio::null;
            options.err = process::stdio::null;
            options.own_unit = true;
            options.bound_lifetime = true;
            auto waiting = process::process::spawn(options);
            if (!waiting) return;
            std::string said;
            while (!state->gone) {
                auto chunk = waiting->read_output_for(std::chrono::milliseconds{200});
                if (!chunk) break;
                if (!*chunk) continue;
                if ((*chunk)->empty()) break;
                said += **chunk;
            }
            if (state->gone) return waiting->kill();
            (void)waiting->wait();
            const auto data = omui::parse_json(said);
            const auto* const next = data ? data->get("last") : nullptr;
            if (!next) {
                // A luban without events, or one that failed: what is shown is asked for again when a person looks.
                return;
            }
            const bool news = next->as_int() > last;
            last = next->as_int();
            if (news && !first) state->posts([alive = std::weak_ptr<void>(state->alive), happened] {
                if (alive.lock()) happened();
            });
            first = false;
        }
    });
}

}  // namespace luban::os
