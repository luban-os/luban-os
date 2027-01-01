// The first start: with no system yet, a `core` system is made and gone into without asking, in one terminal; the next
// start, and another package, go into the system there was.
import std;
import mcpplibs.mtest;
import omui;
import omui.host.headless;
import luban.os;

using namespace mcpplibs::mtest;
using namespace luban::os;

namespace {

// `--json ls` answers the systems there are; `new NAME --edition E` makes one; `run --in system:NAME -- sh -c SCRIPT sh
// WIDE NARROW` is how a terminal goes into one: the script is read by a shell (`-n`), the welcome printed as it would print it.
constexpr std::string_view kLuban = R"sh(#!/bin/sh
here=$(dirname "$0")
case "$1 $2" in
  "--version --json") echo '{"version": "0"}' ;;
  "--json ls")
    if [ -f "$here/main" ]; then echo '{"systems": [{"name": "main", "edition": "'"$(cat "$here/main")"'"}]}'; else echo '{"systems": []}'; fi ;;
  "new "*) echo "$4" > "$here/$2" ;;
  "run --in") sh -n -c "$7" || exit 1; name=${3#system:}
    printf "$9" "Test Linux"
    printf 'inside %s (%s)\n' "$name" "$(cat "$here/$name")"; sleep 30 ;;
esac
)sh";

struct Running {
    App            app;
    omui::AppSpec  spec;
    omui::Headless host{{.size = {900, 640}}};

    explicit Running(const std::filesystem::path& luban, const std::filesystem::path& kept)
        : app{{.device = {.luban = {"/bin/sh", luban.string()}, .sh = {"/bin/sh", "-c"}}, .kept = kept}}, spec{app.spec()} {
        spec.components();
        spec.setup(host.runtime());
        host.mount("main", spec.view());
    }
    ~Running() { spec.teardown(host.runtime()); }
};

}  // namespace

UTest FirstStart__ACoreSystemIsMadeAndGoneInto{"FirstStart.ACoreSystemIsMadeAndGoneInto", tag{"terminal"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;
    const auto dir = std::filesystem::temp_directory_path() / std::format("luban-os-first-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "luban.sh") << kLuban;
    {
        Running first{dir / "luban.sh", dir / "kept"};
        expect(fatal(first.host.wait([&] { first.host.settle(); return first.app.screen().contains("inside main (core)"); }))) << first.app.screen();
        expect(first.host.bounds("edition.core").width == 0.0f) << "nothing is asked";
        expect(first.app.screen().contains("Luban OS") && first.app.screen().contains("main · Test Linux")) << first.app.screen();
        if (const char* const at = std::getenv("LUBAN_PICTURES"); at && *at) {
            first.host.settle();
            (void)first.host.save_png(std::filesystem::path{at} / "welcome-pc.png");
        }
        expect(first.app.terminals() == 1u);
    }
    {
        Running next{dir / "luban.sh", dir / "kept"};
        expect(fatal(next.host.wait([&] { next.host.settle(); return next.app.screen().contains("inside main (core)"); }))) << next.app.screen();
        expect(next.host.bounds("edition.core").width == 0.0f) << "nothing is asked again";
    }
    {
        // Another package: something is to be done again before luban runs. The system that was there is gone into
        // once it is done, and which to make is not asked.
        App            app{{.device = {.luban   = {"/bin/sh", (dir / "luban.sh").string()},
                                       .prepare = "printf 'unpacking\\n'\n: > '" + (dir / "ready").string() + "'\n",
                                       .ready   = dir / "ready",
                                       .sh      = {"/bin/sh", "-c"}},
                            .kept   = dir / "kept"}};
        auto           spec = app.spec();
        omui::Headless host{{.size = {900, 640}}};
        spec.components();
        spec.setup(host.runtime());
        host.mount("main", spec.view());
        expect(fatal(host.wait([&] { host.settle(); return app.screen().contains("inside main (core)"); }))) << app.screen();
        expect(app.screen().contains("unpacking")) << app.screen();
        expect(host.bounds("edition.core").width == 0.0f);
        expect(app.terminals() == 1u);
        // Once done it is not done again: another system is made without it.
        (void)host.runtime().invoke("os.system.create", {.args = omui::Value{}.set("edition", std::string("core"))});
        expect(fatal(host.wait([&] { host.settle(); return app.screen().contains("inside main2"); }))) << app.screen();
        expect(!app.screen().contains("unpacking")) << app.screen();
        spec.teardown(host.runtime());
    }
    {
        // A phone, where the system is there: it is asked once, over the terminal, whether Mui stays on the home screen.
        const auto phone = [&] {
            return luban::os::Options{.device = {.luban = {"/bin/sh", (dir / "luban.sh").string()}, .sh = {"/bin/sh", "-c"}, .phone = true}, .kept = dir / "phone"};
        };
        const auto kept = [&](std::string_view what) {
            std::string value;
            if (std::ifstream file{dir / "phone" / what}; file) std::getline(file, value);
            return value;
        };
        {
            App            app{phone()};
            auto           spec = app.spec();
            omui::Headless host{{.size = {390, 844}}};
            spec.components();
            spec.setup(host.runtime());
            host.mount("main", spec.view());
            expect(fatal(host.wait([&] { host.settle(); return host.bounds("floating.no").width > 0; }))) << app.screen();
            expect(fatal(host.click("floating.no")));
            host.settle();
            expect(host.bounds("floating.no").width == 0.0f);
            if (const char* const at = std::getenv("LUBAN_PICTURES"); at && *at) {
                (void)host.wait([&] { host.settle(); return app.screen().contains("inside main (core)"); });
                host.settle();
                (void)host.save_png(std::filesystem::path{at} / "welcome-phone.png");
            }
            spec.teardown(host.runtime());
        }
        expect(kept("floating-desktop") == "off" && kept("floating-asked") == "yes") << kept("floating-desktop");
    }
    {
        // A first start closed before its system was made (here, while installing): the next one makes it, as the first
        // would have, and nothing is asked.
        std::filesystem::remove(dir / "main");
        const auto starts = [&](std::string prepare) {
            return luban::os::Options{.device = {.luban = {"/bin/sh", (dir / "luban.sh").string()}, .prepare = std::move(prepare), .ready = dir / "installed", .sh = {"/bin/sh", "-c"}},
                                      .kept = dir / "interrupted"};
        };
        const auto shows = [](const luban::os::Options& options, std::string_view words) {
            App            app{options};
            auto           spec = app.spec();
            omui::Headless host{{.size = {900, 640}}};
            spec.components();
            spec.setup(host.runtime());
            host.mount("main", spec.view());
            const bool said = host.wait([&] { host.settle(); return app.screen().contains(words); });
            expect(said) << app.screen();
            expect(host.bounds("edition.core").width == 0.0f) << "nothing is asked";
            spec.teardown(host.runtime());
        };
        shows(starts("printf 'installing\\n'\nsleep 30\n"), "installing");
        shows(starts(": > '" + (dir / "installed").string() + "'\n"), "inside main (core)");
    }
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}};
