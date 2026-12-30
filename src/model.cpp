module luban.os;

import std;
import omui.core;
import omui.view;

namespace luban::os {
namespace {

std::string text_of(const Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? std::string(one->as_string()) : std::string{};
}
std::int64_t int_of(const Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? one->as_int() : 0;
}
bool bool_of(const Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one && one->as_bool();
}
const std::vector<Value>& list_of(const Value& value) {
    static const std::vector<Value> none;
    return value.list() ? *value.list() : none;
}
const std::vector<Value>& list_of(const Value& value, std::string_view key) {
    static const std::vector<Value> none;
    const auto* const one = value.get(key);
    return one && one->list() ? *one->list() : none;
}
std::string words_of(const Value& value, std::string_view key, std::string_view between) {
    std::string out;
    for (const auto& each : list_of(value, key)) out += std::format("{}{}", out.empty() ? "" : between, each.as_string());
    return out;
}
// "agent:dev;via=person" is "dev".
std::string name_of(std::string_view actor) {
    actor = actor.substr(0, actor.find(';'));
    if (const auto colon = actor.find(':'); colon != std::string_view::npos) actor = actor.substr(colon + 1);
    return std::string(actor);
}
std::string command_of(const Value& run) { return words_of(run, "arguments", " "); }
std::string environment_of(const Value& run) {
    const auto* const environment = run.get("environment");
    return environment ? text_of(*environment, "name") : std::string{};
}
std::string tr(std::string_view key, const Value& args = {}) { return omui::translate(std::format("os.{}", key), args); }
// Who did it, as it is read: the person at the application is "you".
std::string shown(std::string_view actor) {
    auto name = name_of(actor);
    return name == "person" ? tr("you") : name;
}
// A key may hold letters, digits, `_`, `.` and `-` alone.
std::string key_of(std::string_view name) {
    std::string out;
    for (const char c : name) out += std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '-' ? c : '-';
    return out.empty() ? "-" : out.substr(0, 128);
}

}  // namespace

std::string colour_of(std::string_view name) {
    constexpr std::array<std::string_view, 8> kColours{"#3b82f6", "#10b981", "#f59e0b", "#ef4444", "#8b5cf6", "#06b6d4", "#ec4899", "#84cc16"};
    std::uint32_t hash = 2166136261u;
    for (const char c : name) hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
    return std::string(kColours[hash % kColours.size()]);
}

std::string ago(std::int64_t then, std::int64_t now) {
    if (then <= 0) return {};
    const auto seconds = std::max<std::int64_t>(0, now - then);
    if (seconds < 60) return tr("just_now");
    if (seconds < 3600) return tr("minutes_ago", Value{}.set("count", seconds / 60));
    if (seconds < 86400) return tr("hours_ago", Value{}.set("count", seconds / 3600));
    return tr("days_ago", Value{}.set("count", seconds / 86400));
}

std::string size_text(double bytes) {
    if (bytes < 1024) return std::format("{:.0f} B", bytes);
    if (bytes < 1024.0 * 1024) return std::format("{:.0f} KB", bytes / 1024);
    if (bytes < 1024.0 * 1024 * 1024) return std::format("{:.1f} MB", bytes / (1024.0 * 1024));
    return std::format("{:.1f} GB", bytes / (1024.0 * 1024 * 1024));
}

std::vector<Row> system_rows(const Value& ls, const Value& ps, std::string_view chosen) {
    std::vector<Row> out;
    for (const auto& system : list_of(ls, "systems")) {
        const auto name = text_of(system, "name");
        const auto runs = std::ranges::count_if(list_of(ps), [&](const Value& run) { return environment_of(run) == name; });
        const auto title = text_of(system, "title");
        out.push_back({key_of(name), Value{}
                                         .set("name", name)
                                         .set("edition", title.empty() ? text_of(system, "edition") : title)
                                         .set("color", colour_of(name))
                                         .set("runs", static_cast<std::int64_t>(runs))
                                         .set("chosen", name == chosen)});
    }
    return out;
}

std::vector<Row> run_rows(const Value& ps, std::string_view system, std::int64_t now) {
    std::vector<Row> out;
    for (const auto& run : list_of(ps)) {
        if (environment_of(run) != system) continue;
        const auto number = int_of(run, "run");
        const auto* const use = run.get("use");
        const auto memory = use ? size_text(static_cast<double>(int_of(*use, "memory"))) : std::string{};
        out.push_back({std::format("run-{}", number),
                       Value{}
                           .set("run", number)
                           .set("command", command_of(run))
                           .set("about", std::format("{} · {}{}", shown(text_of(run, "actor")), ago(int_of(run, "since") / 1000, now), memory.empty() ? "" : " · " + memory))});
    }
    return out;
}

std::vector<Row> generation_rows(const Value& history, std::int64_t now) {
    std::vector<Row> out;
    for (const auto& each : list_of(history, "generations")) {
        const auto number = int_of(each, "generation");
        const auto why = text_of(each, "why");
        out.push_back({std::format("generation-{}", number), Value{}
                                                                  .set("number", number)
                                                                  .set("current", bool_of(each, "in_effect"))
                                                                  .set("title", tr("version", Value{}.set("number", number)))
                                                                  .set("about", std::format("{}{}{}", why, why.empty() ? "" : " · ", ago(int_of(each, "made") / 1000, now)))});
    }
    std::ranges::reverse(out);
    return out;
}

std::vector<Row> agent_rows(const Value& agents, const Value& ps, const Value& may) {
    std::vector<Row> out;
    std::int64_t     participant = 0;
    for (const auto& agent : list_of(agents)) {
        const auto name = text_of(agent, "name");
        const Value* running = nullptr;
        for (const auto& run : list_of(ps))
            if (bool_of(run, "agent") && name_of(text_of(run, "actor")) == name) running = &run;
        const bool waits = std::ranges::any_of(list_of(may, "questions"), [&](const Value& one) { return name_of(text_of(one, "who")) == name && text_of(one, "state") == "waits"; });
        out.push_back({key_of(name), Value{}
                                         .set("name", name)
                                         .set("participant", participant++)
                                         .set("purpose", text_of(agent, "purpose"))
                                         .set("runs", running != nullptr)
                                         .set("run", running ? int_of(*running, "run") : 0)
                                         .set("waits", waits)
                                         .set("doing", running ? command_of(*running) : std::string{})
                                         .set("state", waits ? tr("waits_for_you") : running ? tr("in_environment", Value{}.set("name", environment_of(*running))) : tr("not_running"))});
    }
    // Those at work first, those that wait before them.
    std::ranges::stable_sort(out, {}, [](const Row& row) { return std::pair{!bool_of(row.fields, "waits"), !bool_of(row.fields, "runs")}; });
    return out;
}

std::vector<Row> question_rows(const Value& may, std::int64_t now) {
    std::vector<Row> out;
    for (const auto& one : list_of(may, "questions")) {
        if (text_of(one, "state") != "waits") continue;
        const auto number = int_of(one, "question");
        out.push_back({std::format("question-{}", number), Value{}
                                                             .set("question", number)
                                                             .set("title", tr("asks", Value{}.set("who", shown(text_of(one, "who")))))
                                                             .set("what", text_of(one, "what"))
                                                             .set("where", tr("question_detail", Value{}.set("verb", text_of(one, "verb")).set("run", int_of(one, "run"))))
                                                             .set("when", ago(int_of(one, "asked") / 1000, now))});
    }
    return out;
}

std::vector<Row> grant_rows(const Value& may, std::int64_t now) {
    std::vector<Row> out;
    for (const auto& one : list_of(may, "lasting")) {
        const auto word = text_of(one, "word");
        auto about = words_of(one, "verbs", ", ");
        if (const auto places = words_of(one, "places", ", "); !places.empty()) about += std::format("{}{}", about.empty() ? "" : " · ", places);
        if (const auto until = int_of(one, "until"); until > 0) about += std::format(" · {}", tr("until_later", Value{}.set("hours", std::max<std::int64_t>(1, (until / 1000 - now) / 3600))));
        if (const auto used = int_of(one, "used"); used > 0) about += std::format(" · {}", tr("used", Value{}.set("when", ago(used / 1000, now))));
        const auto* const back = one.get("back");
        out.push_back({key_of(word), Value{}
                                         .set("word", word)
                                         .set("title", std::format("{} · {}", shown(text_of(one, "who")), tr("effect_" + text_of(one, "effect"))))
                                         .set("about", about.empty() ? text_of(one, "instead") : about)
                                         .set("back", back && back->list() && !back->list()->empty())});
    }
    return out;
}

std::vector<Row> missing_rows(const Value& setup) {
    std::vector<Row> out;
    for (const auto& ability : list_of(setup, "abilities")) {
        if (bool_of(ability, "there")) continue;
        out.push_back({key_of(text_of(ability, "name")), Value{}.set("what", text_of(ability, "what")).set("otherwise", text_of(ability, "otherwise"))});
    }
    return out;
}

std::vector<std::string> answer_words(std::int64_t question, std::string_view answer) {
    const auto number = std::to_string(question);
    if (answer == "once") return {"allow", number};
    if (answer == "2h") return {"allow", number, "--for", "2h"};
    if (answer == "always") return {"allow", number, "--always"};
    return {"deny", number};
}

}  // namespace luban::os
