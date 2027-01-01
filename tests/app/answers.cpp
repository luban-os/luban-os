// What `luban --json` answered (luban 2026.12.30.1, in a home of its own), and a system with two versions of the same
// shapes: the facts the tests give the application.
import std;
import omui.core;
import luban.os;

namespace answers {

static omui::Value json(std::string_view text) {
    auto out = omui::parse_json(text);
    return out ? std::move(*out) : omui::Value{};
}

static constexpr std::string_view kMay = R"({"given":[],"lasting":[{"asks_first":["run.beside"],"by":"luban","effect":"external","grant":"agent:admin=external#runs","instead":"may = \"none\" in [admin] of may.toml","places":["runs","agents"],"who":"agent:admin","word":"g9dc1f1"}],"model":"guarded","owner":"person","questions":[{"asked":1798604564657,"of":[4],"place":"runs/new/3bc7","question":1,"run":4,"state":"waits","verb":"run.beside","what":"start /usr/bin/true beside what asks for it, in `direct`, where it may do all that its owner may","who":"agent:dev;via=person"}]})";
static constexpr std::string_view kRuns = R"([{"actor":"agent:dev;via=person","agent":true,"arguments":["sh","-c","sleep 40"],"environment":{"name":"direct","network":"all"},"run":4,"since":1798604564650,"state":"running","terminal":true,"use":{"memory":2883584,"processor":0,"programs":[]},"work":"/tmp/proj"},{"actor":"person","agent":false,"arguments":["cargo","build"],"environment":{"name":"dev"},"run":5,"since":1798604564650,"state":"running","use":{"memory":73400320}}])";
static constexpr std::string_view kAgents = R"([{"always":true,"in":"confined","name":"admin","named":true,"program":[],"purpose":"You look after this Luban system for its owner, and work with them.","tick":1800},{"always":false,"by":"person","name":"dev","named":true,"program":["sh"],"purpose":"tries the app","run":4,"state":"running"}])";
static constexpr std::string_view kSetup = R"({"abilities":[{"name":"names","there":true,"what":"a branch is found at the project's own path"},{"missing":"the system gives luban no group that a program cannot leave","name":"kept","otherwise":"a program that makes itself a background service leaves it","there":false,"what":"all that a run starts stays with it"}]})";
static constexpr std::string_view kSystems = R"({"systems":[{"name":"dev","title":"Ubuntu 24.04","edition":"ubuntu","generation":2},{"name":"work","title":"","edition":"Arch Linux","generation":1}]})";
static constexpr std::string_view kHistory = R"({"system":"dev","generations":[{"generation":1,"in_effect":false,"made":1798000000000,"why":"new"},{"generation":2,"in_effect":true,"made":1798100000000,"why":"install git"}]})";

luban::os::Facts facts(bool asks) {
    luban::os::Facts out;
    out.version = json(R"({"client":"luban","interface":1,"version":"2026.12.30.1"})");
    out.setup = json(kSetup);
    out.systems = json(kSystems);
    out.runs = json(kRuns);
    out.agents = json(kAgents);
    out.may = json(kMay);
    if (!asks) out.may.set("questions", std::vector<omui::Value>{});
    out.history = json(kHistory);
    return out;
}

// The same, with the one request saying `what`.
luban::os::Facts facts_asking(std::string_view what) {
    constexpr std::string_view said = "start /usr/bin/true beside what asks for it, in `direct`, where it may do all that its owner may";
    std::string may{kMay};
    may.replace(may.find(said), said.size(), what);
    auto out = facts(true);
    out.may = json(may);
    return out;
}

}  // namespace answers
