// The first start: with no system yet, the editions are offered; choosing one makes it and goes into it, in one
// terminal; and the next start goes straight into it. A luban of the test's own stands for the real one.
import std;
import mcpplibs.mtest;
import omui;
import omui.host.headless;
import luban.os;

using namespace mcpplibs::mtest;
using namespace luban::os;

namespace {

// `--json ls` answers the systems there are; `new NAME --edition E` makes one; `enter NAME` says so and waits.
constexpr std::string_view kLuban = R"sh(#!/bin/sh
here=$(dirname "$0")
case "$1 $2" in
  "--version --json") echo '{"version": "0"}' ;;
  "--json ls")
    if [ -f "$here/main" ]; then echo '{"systems": [{"name": "main", "edition": "'"$(cat "$here/main")"'"}]}'; else echo '{"systems": []}'; fi ;;
  "new main") echo "$4" > "$here/main" ;;
  "enter main") printf 'inside main (%s)\n' "$(cat "$here/main")"; sleep 30 ;;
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

UTest FirstStart__AnEditionIsChosenAndGoneInto{"FirstStart.AnEditionIsChosenAndGoneInto", tag{"terminal"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;
    const auto dir = std::filesystem::temp_directory_path() / std::format("luban-os-first-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "luban.sh") << kLuban;
    {
        Running first{dir / "luban.sh", dir / "kept"};
        expect(fatal(first.host.wait([&] { first.host.settle(); return first.host.bounds("edition.core").width > 0; }))) << "the editions are offered";
        expect(first.app.terminals() == 0u);
        expect(fatal(first.host.click("edition.core")));
        expect(fatal(first.host.wait([&] { return first.app.screen().contains("inside main (core)"); }))) << first.app.screen();
        expect(first.app.terminals() == 1u);
    }
    {
        Running next{dir / "luban.sh", dir / "kept"};
        expect(fatal(next.host.wait([&] { next.host.settle(); return next.app.screen().contains("inside main (core)"); }))) << next.app.screen();
        expect(next.host.bounds("edition.core").width == 0.0f) << "nothing is asked again";
    }
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}};
