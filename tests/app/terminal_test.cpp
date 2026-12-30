// A terminal is a real one: the program's output is on the screen, and what a person types reaches it.
import std;
import mcpplibs.mtest;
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
