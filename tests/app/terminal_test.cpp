// A terminal is a real one: the program's output is on the screen, and what a person types reaches it.
import std;
import mcpplibs.mtest;
import mlibs.i18n;
import mlibs.i18n.cldr;
import omui;
import omui.host.headless;
import luban.os;

using namespace mcpplibs::mtest;
using namespace luban::os;

UTest Terminal__WhatIsTypedReachesTheProgram{"Terminal.WhatIsTypedReachesTheProgram", tag{"terminal"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;  // the shells of other systems are not typed to here
    App            app{{.device = {.shell = {"/bin/sh", "-c", "printf 'ready\\n'; read line; printf 'got %s\\n' \"$line\"; sleep 5"}}}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    host.settle();
    expect(host.bounds("edition.core").width == 0.0f) << "no luban here: nothing to choose among";
    expect(fatal(host.click("welcome.machine")));  // no luban here: this machine's own terminal is asked for
    host.settle();
    expect(fatal(app.terminals() == 1u)) << (app.troubles().empty() ? "" : app.troubles().front());
    expect(fatal(host.wait([&] { return app.screen().contains("ready"); }))) << app.screen();
    host.settle();
    expect(fatal(host.click("screen.1")));
    host.type("luban");
    host.key(omui::Key::enter);
    expect(host.wait([&] { return app.screen().contains("got luban"); })) << app.screen();
    spec.teardown(host.runtime());
}};

// A program that did not end well keeps its tab, and the screen says how it ended: a phone's person is told when the
// system ends what an application runs.
UTest Terminal__HowAProgramEndedIsSaid{"Terminal.HowAProgramEndedIsSaid", tag{"terminal"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;
    App            app{{.device = {.shell = {"/bin/sh", "-c", "printf 'at work\\n'; exit 137"}, .phone = true}}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {420, 800}}};
    spec.components();
    // The words, so that the lines said are read as a person reads them.
    omui::languages().edit([](mlibs::i18n::Library& library) { mlibs::i18n::cldr::add_to(library); });
    for (const auto& [name, text] : spec.catalogs)
        if (name == "en") (void)omui::languages().add_messages(*mlibs::i18n::Locale::parse("en"), text, name);
    omui::languages().request({*mlibs::i18n::Locale::parse("en")});
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    host.settle();
    expect(fatal(host.click("welcome.machine")));
    expect(fatal(host.wait([&] { return app.screen().contains("status 137"); }))) << app.screen();
    expect(app.screen().contains("at work")) << app.screen();
    expect(app.screen().contains("Android")) << app.screen();
    expect(app.terminals() == 1u);
    spec.teardown(host.runtime());
}};

// A program that writes faster than its screen is made waits for it, as at any terminal: what waits is bounded, none of
// it is lost, a frame spends a bounded time on it, and a terminal closed meanwhile is closed.
UTest Terminal__AProgramWaitsForItsScreen{"Terminal.AProgramWaitsForItsScreen", tag{"terminal"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;
    const auto mark = std::filesystem::temp_directory_path() / std::format("luban-os-wrote-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    App        app{{.device = {.shell = {"/bin/sh", "-c", std::format("seq 1 800000; : > '{}'; read line", mark.string())}}}};
    auto       spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    host.settle();
    expect(fatal(host.click("welcome.machine")));
    host.settle();
    std::this_thread::sleep_for(std::chrono::milliseconds(700));    // (no frame: nothing is taken)
    expect(!std::filesystem::exists(mark)) << "it waits";
    double longest = 0;
    const auto begun = std::chrono::steady_clock::now();
    const auto since = [](auto at) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - at).count(); };
    while (!(std::filesystem::exists(mark) && app.screen().contains("800000")) && since(begun) < 60000) {
        const auto frame = std::chrono::steady_clock::now();
        host.step({});
        longest = std::max(longest, since(frame));
    }
    expect(std::filesystem::exists(mark) && app.screen().contains("799999") && app.screen().contains("800000")) << app.screen();
    // (An upper bound a loaded machine keeps too; the time itself is told.)
    expect(longest < 250) << longest;
    std::println("5.3 MB on the screen in {:.0f} ms, the longest frame {:.1f} ms", since(begun), longest);
    // Another, closed while its program waits.
    (void)host.runtime().invoke("os.tab.new", {.args = omui::Value{}.set("system", std::string{})});
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const auto closing = std::chrono::steady_clock::now();
    spec.teardown(host.runtime());
    expect(since(closing) < 5000) << since(closing);
    std::filesystem::remove(mark);
}};

// The tabs stay where they are when another is shown: the place of its `×` is every tab's.
UTest Terminal__TabsStayWhereTheyAre{"Terminal.TabsStayWhereTheyAre", tag{"terminal"}, [] {
    App            app{{.device = {.shell = {"/bin/sh"}}, .programs = false}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    std::shared_ptr<void> bar;
    if (spec.bar) bar = spec.bar.frame(host.runtime(), spec.frame);
    host.settle();
    for (int i = 0; i < 2; ++i) {
        (void)host.runtime().invoke("os.tab.new", {.args = omui::Value{}.set("system", std::string{})});
        host.settle();
    }
    const auto paths = [&] {
        std::vector<std::string> all;
        host.runtime().walk([&](omui::NodeId node, int) {
            if (const auto path = host.runtime().path(node); path.ends_with("tabs.title")) all.push_back(path);
        });
        return all;
    }();
    expect(fatal(paths.size() == 2u)) << paths.size();
    const auto at = [&] { return std::pair{host.bounds(paths[0]), host.bounds(paths[1])}; };
    const auto second_shown = at();    // the newest is in front
    (void)host.runtime().invoke("os.tab.show", {.args = omui::Value{}.set("id", 1)});
    host.settle();
    const auto first_shown = at();
    expect(first_shown.first.x == second_shown.first.x && first_shown.second.x == second_shown.second.x)
        << std::format("{} {} then {} {}", second_shown.first.x, second_shown.second.x, first_shown.first.x, first_shown.second.x);
    bar.reset();
    spec.teardown(host.runtime());
}};

// More tabs than have room at their widest narrow together, as a browser's do; every one stays in the bar and can be
// shown and closed.
UTest Terminal__AClosedTabCanBeHadBackForAWhile{"Terminal.AClosedTabCanBeHadBackForAWhile", tag{"terminal"}, [] {
    App            app{{.device = {.shell = {"/bin/sh"}}, .programs = false}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    std::shared_ptr<void> bar;
    if (spec.bar) bar = spec.bar.frame(host.runtime(), spec.frame);
    host.settle();
    (void)host.runtime().invoke("os.tab.new", {.args = omui::Value{}.set("system", std::string{})});
    host.settle();
    const auto tabs = [&] {
        std::size_t count = 0;
        host.runtime().walk([&](omui::NodeId node, int) { count += host.runtime().path(node).ends_with("tabs.title"); });
        return count;
    };
    const auto before = tabs();
    expect(host.click("tabs.close"));
    host.settle();
    expect(tabs() + 1 == before) << "a press on the close button closes it" << tabs() << before;
    (void)host.runtime().invoke("os.tab.reopen", {});
    host.settle();
    expect(tabs() == before);
    expect(host.click("tabs.close"));
    host.settle();
    host.advance(omui::seconds(31));
    host.settle();
    (void)host.runtime().invoke("os.tab.reopen", {});
    host.settle();
    expect(tabs() + 1 == before) << "its time is over" << tabs();
    // Closing another ends none early: both are had back, the last one first.
    while (tabs() < 2) {
        (void)host.runtime().invoke("os.tab.new", {.args = omui::Value{}.set("system", std::string{})});
        host.settle();
    }
    const auto two = tabs();
    expect(host.click("tabs.close"));
    host.settle();
    expect(host.click("tabs.close"));
    host.settle();
    expect(tabs() + 2 == two) << tabs() << two;
    (void)host.runtime().invoke("os.tab.reopen", {});
    (void)host.runtime().invoke("os.tab.reopen", {});
    host.settle();
    expect(tabs() == two) << tabs() << two;
    bar.reset();
    spec.teardown(host.runtime());
}};

UTest Terminal__ManyTabsShareTheBarAndCanBeClosed{"Terminal.ManyTabsShareTheBarAndCanBeClosed", tag{"terminal"}, [] {
    App            app{{.device = {.shell = {"/bin/sh"}}, .programs = false}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    std::shared_ptr<void> bar;
    if (spec.bar) bar = spec.bar.frame(host.runtime(), spec.frame);
    host.settle();
    for (int i = 0; i < 16; ++i) {
        (void)host.runtime().invoke("os.tab.new", {.args = omui::Value{}.set("system", std::string{})});
        host.settle();
    }
    const auto named = [&](std::string_view id) {
        std::vector<std::string> all;
        host.runtime().walk([&](omui::NodeId node, int) {
            if (const auto path = host.runtime().path(node); path.ends_with(id) && host.bounds(path).width > 0) all.push_back(path);
        });
        return all;
    };
    const auto tabs = named("tabs.show");
    expect(fatal(tabs.size() == 16u)) << tabs.size();
    for (const auto& tab : tabs) expect(host.bounds(tab).right() <= host.bounds("top.new").x + 0.5f) << tab << host.bounds(tab).right();
    auto closes = named("tabs.close");
    expect(fatal(closes.size() == 1u)) << "in a crowd, the one shown" << closes.size();
    expect(host.click(closes.front()));
    host.settle();
    expect(named("tabs.show").size() == 15u);
    expect(host.click(named("tabs.show").front()));    // another is shown, and closed
    host.settle();
    closes = named("tabs.close");
    expect(fatal(closes.size() == 1u));
    expect(host.click(closes.front()));
    host.settle();
    expect(named("tabs.show").size() == 14u);
    (void)host.runtime().invoke("os.tab.reopen", {});    // the one closed last, as it was
    host.settle();
    expect(named("tabs.show").size() == 15u);
    (void)host.runtime().invoke("os.tab.reopen", {});    // and the one closed before it
    host.settle();
    expect(named("tabs.show").size() == 16u);
    (void)host.runtime().invoke("os.tab.reopen", {});    // there is no other to have back
    host.settle();
    expect(named("tabs.show").size() == 16u);
    bar.reset();
    spec.teardown(host.runtime());
}};

// A press of + opens a terminal; held, it drops the ways to open one instead, and a press of the × it has turned
// into puts them away.
UTest Terminal__PlusOpensATerminalAndHeldDropsTheMenu{"Terminal.PlusOpensATerminalAndHeldDropsTheMenu", tag{"terminal"}, [] {
    App            app{{.device = {.shell = {"/bin/sh"}}, .programs = false}};
    auto           spec = app.spec();
    omui::Headless host{{.size = {800, 600}}};
    spec.components();
    spec.setup(host.runtime());
    host.mount("main", spec.view());
    std::shared_ptr<void> bar;
    if (spec.bar) bar = spec.bar.frame(host.runtime(), spec.frame);
    host.settle();
    const auto tabs = [&] {
        std::size_t count = 0;
        host.runtime().walk([&](omui::NodeId node, int) { count += host.runtime().path(node).ends_with("tabs.title"); });
        return count;
    };
    const auto offered = [&] { return host.bounds("new.here").width > 0; };
    const auto before = tabs();
    expect(host.click("top.new"));
    host.settle();
    expect(tabs() == before + 1 && !offered()) << "a press opens a terminal" << tabs();
    const auto on = host.bounds("top.new");
    const omui::Point at{on.x + on.width / 2, on.y + on.height / 2};
    host.step({omui::PointerEvent{.kind = omui::PointerKind::down, .position = at, .button = omui::MouseButton::left, .buttons = 1}});
    host.advance(omui::seconds(1.5));
    host.step({omui::PointerEvent{.kind = omui::PointerKind::up, .position = at, .button = omui::MouseButton::left}});
    host.settle();
    expect(offered() && tabs() == before + 1) << "held: the menu, and no terminal";
    expect(host.click("top.new"));
    host.settle();
    expect(!offered() && tabs() == before + 1) << "its x puts the menu away";
    bar.reset();
    spec.teardown(host.runtime());
}};
