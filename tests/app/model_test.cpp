// The rows the views are given, made of what luban answered.
import std;
import mcpplibs.mtest;
import mcpplibs.os.platform;
import omui.core;
import omui.view;
import luban.os;

namespace answers {
luban::os::Facts facts(bool asks);    // answers.cpp
}

using namespace mcpplibs::mtest;
using namespace luban::os;
using omui::Value;

namespace {
std::string text_of(const omui::Row& row, std::string_view key) {
    const auto* const one = row.fields.get(key);
    return one ? std::string(one->as_string()) : std::string{};
}
std::int64_t int_of(const omui::Row& row, std::string_view key) {
    const auto* const one = row.fields.get(key);
    return one ? one->as_int() : -1;
}
}  // namespace

UTest Model__SystemsSayHowManyRunInThem{"Model.SystemsSayHowManyRunInThem", tag{"model"}, [] {
    const auto facts = answers::facts(true);
    const auto rows = system_rows(facts.systems, facts.runs, "dev");
    expect(fatal(rows.size() == 2));
    expect(rows[0].key == "dev" && int_of(rows[0], "runs") == 1 && rows[0].fields.get("chosen")->as_bool());
    expect(text_of(rows[1], "edition") == "Arch Linux") << "where a system has no title, its edition";
    expect(colour_of("dev") == text_of(rows[0], "color") && colour_of("dev") != colour_of("work"));
}};

UTest Model__WhatWaitsIsAskedWithItsNumber{"Model.WhatWaitsIsAskedWithItsNumber", tag{"model"}, [] {
    const auto rows = question_rows(answers::facts(true).may, 1798604600);
    expect(fatal(rows.size() == 1));
    expect(int_of(rows[0], "question") == 1);
    expect(text_of(rows[0], "what").contains("/usr/bin/true"));
    expect(answer_words(1, "once") == std::vector<std::string>{"allow", "1"});
    expect(answer_words(1, "2h") == std::vector<std::string>{"allow", "1", "--for", "2h"});
    expect(answer_words(1, "always") == std::vector<std::string>{"allow", "1", "--always"});
    expect(answer_words(1, "deny") == std::vector<std::string>{"deny", "1"});
    expect(answer_words(1, "anything else") == std::vector<std::string>{"deny", "1"}) << "what is not understood lets nothing";
}};

UTest Model__TheRunsOfOneSystemAreItsOwn{"Model.TheRunsOfOneSystemAreItsOwn", tag{"model"}, [] {
    const auto rows = run_rows(answers::facts(true).runs, "dev", 1798604600);
    expect(fatal(rows.size() == 1));
    expect(int_of(rows[0], "run") == 5 && text_of(rows[0], "command") == "cargo build");
}};

UTest Model__VersionsAreNewestFirst{"Model.VersionsAreNewestFirst", tag{"model"}, [] {
    const auto rows = generation_rows(answers::facts(true).history, 1798604600);
    expect(fatal(rows.size() == 2));
    expect(int_of(rows[0], "number") == 2 && rows[0].fields.get("current")->as_bool());
}};

UTest Model__AnAgentThatWaitsStandsFirst{"Model.AnAgentThatWaitsStandsFirst", tag{"model"}, [] {
    const auto facts = answers::facts(true);
    const auto rows = agent_rows(facts.agents, facts.runs, facts.may);
    expect(fatal(rows.size() == 2));
    expect(rows[0].key == "dev" && int_of(rows[0], "run") == 4 && rows[0].fields.get("waits")->as_bool());
    expect(rows[1].key == "admin" && int_of(rows[1], "run") == 0);
}};

UTest Model__WhatIsNotThereIsListedWithWhatIsDoneInstead{"Model.WhatIsNotThereIsListedWithWhatIsDoneInstead", tag{"model"}, [] {
    const auto rows = missing_rows(answers::facts(true).setup);
    expect(fatal(rows.size() == 1));
    expect(rows[0].key == "kept" && text_of(rows[0], "otherwise").contains("background"));
}};

UTest Model__WhatIsLetForLongerCanBeNamed{"Model.WhatIsLetForLongerCanBeNamed", tag{"model"}, [] {
    const auto rows = grant_rows(answers::facts(true).may, 1798604600);
    expect(fatal(rows.size() == 1));
    expect(text_of(rows[0], "word") == "g9dc1f1");
}};

UTest Device__APackageCarriesLubanAndXlings{"Device.APackageCarriesLubanAndXlings", tag{"model"}, [] {
    const auto dir = std::filesystem::temp_directory_path() / std::format("luban-os-package-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    const auto beside = dir / "package", home = dir / "home";
    const std::string exe = mcpplibs::os::is_windows ? ".exe" : "";
    const auto file = [](const std::filesystem::path& at) {
        std::filesystem::create_directories(at.parent_path());
        std::ofstream(at) << "";
    };
    file(beside / "luban" / "bin" / ("luban" + exe));
    file(beside / "xlings" / "bin" / ("xlings" + exe));
    std::filesystem::create_directories(home);
    // The machine's own luban is used; it has no xlings, so the package's is installed.
    Device has{.luban = {"/usr/bin/luban"}, .sh = {"/bin/sh", "-c"}};
    carries(has, beside, home);
    expect(has.luban.size() == 1 && has.luban.front() == "/usr/bin/luban") << has.luban.front();
    expect(has.prepare.contains("self install") && has.ready == home / ".luban-os-installed") << "ready after the last step" << has.prepare;
    // It has neither: both are the package's.
    Device none{.sh = {"/bin/sh", "-c"}};
    carries(none, beside, home);
    expect(fatal(none.luban.size() == 1)) << "the package's luban";
    expect(none.luban.front().contains("package/luban/bin/luban")) << none.luban.front();
    expect(none.prepare.contains("self install")) << none.prepare;
    // Without a shell that reads lines, what installs is run as it is.
    Device shellless{};
    carries(shellless, beside, home);
    expect(shellless.prepare.empty() && shellless.install.size() > 2 && shellless.install.back() == "install");
    // A macOS bundle keeps them among its resources.
    file(dir / "Luban.app" / "Contents" / "Resources" / "luban" / "bin" / ("luban" + exe));
    Device bundle{};
    carries(bundle, dir / "Luban.app" / "Contents" / "MacOS", home);
    expect(fatal(bundle.luban.size() == 1)) << "found among the resources";
    expect(bundle.luban.front().contains("Contents/Resources/luban/bin/luban")) << bundle.luban.front();
    // The machine has both: nothing of the package's is used.
    file(home / ".xlings" / "bin" / ("xlings" + exe));
    Device with{.luban = {"/usr/bin/luban"}, .sh = {"/bin/sh", "-c"}};
    carries(with, beside, home);
    expect(with.luban.front() == "/usr/bin/luban" && with.prepare.empty()) << "the person's are used";
    Device bare{};
    carries(bare, dir / "nowhere", home);
    expect(bare.luban.empty() && bare.prepare.empty() && bare.install.empty());
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}};
