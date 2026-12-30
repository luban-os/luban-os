// The application without a screen: told what luban answered, drawn wide and narrow, pressed as a person presses.
// With LUBAN_PICTURES=DIR, it also writes pictures of itself there.
import std;
import mcpplibs.mtest;
import mlibs.i18n;
import mlibs.i18n.cldr;
import omui;
import omui.host.headless;
import luban.os;

namespace answers {
luban::os::Facts facts(bool asks);    // answers.cpp
}

using namespace mcpplibs::mtest;
using namespace luban::os;

namespace {

void speaks(const omui::AppSpec& spec, std::string_view tag) {
    auto& languages = omui::languages();
    languages.edit([](mlibs::i18n::Library& library) { mlibs::i18n::cldr::add_to(library); });
    for (const auto& [name, text] : spec.catalogs)
        if (const auto locale = mlibs::i18n::Locale::parse(name)) (void)languages.add_messages(*locale, text, name);
    if (const auto locale = mlibs::i18n::Locale::parse(tag)) languages.request({*locale});
}

struct Shown {
    App                   app;
    omui::AppSpec         spec;
    omui::Headless        host;
    std::shared_ptr<void> bar;    // the title bar, mounted as a window would (first to go)

    explicit Shown(omui::Size size, Options options = {.device = {.luban = {"/nowhere/luban"}}, .programs = false}, bool dark = false)
        : app{std::move(options)}, spec{app.spec()}, host{{.size = size, .background = omui::Color::transparent(), .theme = brand_theme(dark)}} {
        spec.components();
        speaks(spec, "zh-Hans");
        spec.setup(host.runtime());
        host.mount("main", spec.view());
        if (spec.bar) bar = spec.bar.frame(host.runtime(), spec.frame);
        host.settle();
    }
    ~Shown() { spec.teardown(host.runtime()); }
    void tells(const Facts& facts, std::string_view chosen = {}) {
        app.told(facts, chosen);
        host.settle();
    }
    void goes(std::string_view page) {
        app.go(page);
        host.settle();
    }
    bool sees(std::string_view id) const { return host.bounds(id).width > 0; }
};

constexpr omui::Size kWide{1180, 760}, kPhone{390, 844};

}  // namespace

UTest Pages__EveryPageReadsAndShowsWideAndNarrow{"Pages.EveryPageReadsAndShowsWideAndNarrow", tag{"pages"}, [] {
    for (const auto size : {kWide, kPhone}) {
        Shown shown{size};
        shown.tells(answers::facts(true), "dev");
        expect(!shown.sees("home.all")) << "it opens as the terminal";
        expect(shown.sees("top.avatar") && shown.sees("top.new"));
        for (const auto page : {"home", "system", "agents", "settings", "grants", "machine"}) {
            shown.goes(page);
            const auto id = std::format("{}.all", page);
            expect(shown.sees(id)) << page << size.width;
            const auto box = shown.host.bounds(id);
            expect(box.x >= 0 && box.right() <= size.width) << std::format("{} at {}: {} … {}", page, size.width, box.x, box.right());
        }
        shown.goes("");
        expect(!shown.sees("home.all"));
        expect(shown.app.troubles().empty()) << (shown.app.troubles().empty() ? "" : shown.app.troubles().front());
    }
}};

UTest Pages__TheAvatarOpensTheSheetAndEscapeClosesIt{"Pages.TheAvatarOpensTheSheetAndEscapeClosesIt", tag{"pages"}, [] {
    Shown shown{kWide};
    shown.tells(answers::facts(true));
    expect(shown.host.click("top.avatar"));
    shown.host.settle();
    expect(shown.sees("home.all"));
    shown.host.key(omui::Key::escape);
    shown.host.settle();
    expect(!shown.sees("home.all"));
}};

UTest Pages__ASystemsPageOpensATerminalInIt{"Pages.ASystemsPageOpensATerminalInIt", tag{"pages"}, [] {
    Shown shown{kWide};
    shown.tells(answers::facts(true));
    shown.goes("home");
    expect(shown.host.click("home.name"));    // the first system's row
    shown.host.settle();
    expect(shown.host.text("system.enter") == "打开终端") << shown.host.text("system.enter");
    expect(shown.sees("system.remove"));
    expect(shown.host.click("system.enter"));
    shown.host.settle();
    expect(shown.app.terminals() == 1u);
    expect(!shown.sees("system.all")) << "the terminal is what is shown then";
}};

UTest Pages__TheAvatarShowsTheState{"Pages.TheAvatarShowsTheState", tag{"pages"}, [] {
    Shown without{kWide, {.programs = false}};
    expect(without.app.face() == Face::asleep);

    Shown shown{kWide};
    shown.tells(answers::facts(true));
    expect(shown.app.face() == Face::looking && shown.sees("ask.once"));
    expect(shown.host.click("ask.once"));
    shown.host.settle(omui::seconds(0.2));
    shown.app.told(answers::facts(false));
    shown.host.step();
    expect(shown.app.face() == Face::glad) << face_name(shown.app.face());
    shown.host.advance(omui::seconds(2));
    expect(shown.app.face() == Face::resting && !shown.sees("ask.once"));
}};

UTest Pages__APhoneHasTheKeysItsKeyboardLacks{"Pages.APhoneHasTheKeysItsKeyboardLacks", tag{"pages"}, [] {
    Shown shown{kPhone, {.device = {.luban = {"/nowhere/luban"}}, .touch = true, .programs = false}};
    expect(!shown.sees("key.Tab")) << "no terminal, no keys";
    shown.app.shows("sh", "", "$ ");
    shown.host.settle();
    expect(shown.sees("key.Tab") && shown.sees("key.ctrl") && shown.sees("key.PageDown"));
    const auto last = shown.host.bounds("key.PageDown");
    expect(last.right() <= kPhone.width && last.bottom() <= kPhone.height);
    Shown wide{kWide};
    expect(!wide.sees("key.Tab"));
}};

void touches(Shown& shown, omui::PointerKind kind, omui::Point at) {
    omui::PointerEvent touch;
    touch.kind = kind;
    touch.position = at;
    touch.type = omui::PointerType::touch;
    touch.button = omui::MouseButton::left;
    touch.buttons = kind == omui::PointerKind::up ? 0 : 1;
    shown.host.step({touch});
}

UTest Pages__APhoneFloatsMuiInPlaceOfTheBar{"Pages.APhoneFloatsMuiInPlaceOfTheBar", tag{"pages"}, [] {
    Shown shown{kPhone, {.device = {.luban = {"/nowhere/luban"}}, .touch = true, .programs = false}};
    shown.app.shows("sh", "", "$ ");
    shown.tells(answers::facts(false));
    expect(!shown.sees("top.avatar") && shown.sees("mui")) << "no title bar";
    expect(shown.app.troubles().empty()) << (shown.app.troubles().empty() ? "" : shown.app.troubles().front());
    const auto at_first = shown.host.bounds("mui");
    expect(at_first.right() <= kPhone.width && at_first.x > kPhone.width / 2) << at_first.x;
    expect(shown.host.click("mui"));
    shown.host.settle();
    expect(shown.sees("tabs.show") && shown.sees("new.shell") && shown.sees("to.settings"));
    expect(shown.host.click("mui"));
    shown.host.settle();
    expect(!shown.sees("new.shell"));

    // Carried to the left and let go: it stays at that side, and nothing opened.
    const omui::Point taken{at_first.x + 26, at_first.y + 26};
    touches(shown, omui::PointerKind::down, taken);
    for (int step = 1; step <= 6; ++step) touches(shown, omui::PointerKind::move, {taken.x - 45.0f * step, taken.y - 40.0f * step});
    touches(shown, omui::PointerKind::up, {taken.x - 270, taken.y - 240});
    shown.host.settle();
    const auto left_there = shown.host.bounds("mui");
    expect(std::abs(left_there.x - Floating::kGap) < 1) << left_there.x;
    expect(std::abs(left_there.y - (at_first.y - 240)) < 2) << std::format("{} from {}", left_there.y, at_first.y);
    expect(!shown.sees("new.shell")) << "carried, not tapped";

    // A smaller room for a while (a keyboard) keeps it in sight; the room back, it is where it was put.
    shown.host.runtime().resize({kPhone.width, 320}, 1);
    shown.host.settle();
    expect(shown.host.bounds("mui").bottom() <= 320 - 104) << shown.host.bounds("mui").bottom();
    shown.host.runtime().resize(kPhone, 1);
    shown.host.settle();
    expect(std::abs(shown.host.bounds("mui").y - left_there.y) < 1) << shown.host.bounds("mui").y;

    // Something waits: marked on it, and answered in what it drops.
    shown.tells(answers::facts(true));
    expect(shown.sees("mui.mark"));
    expect(shown.host.click("mui"));
    shown.host.settle();
    expect(shown.sees("ask.once") && shown.sees("ask.deny"));
    expect(shown.host.click("ask.once"));
    shown.host.settle(omui::seconds(0.2));
    expect(!shown.sees("new.shell")) << "an answer closes it";
}};

UTest Pages__Pictures{"Pages.Pictures", tag{"pictures"}, [] {
    const char* const at = std::getenv("LUBAN_PICTURES");
    if (!at || !*at) return;
    const std::filesystem::path dir{at};
    std::filesystem::create_directories(dir);
    constexpr std::string_view said = "$ ~ luban ls\n  dev    Ubuntu 24.04   2 版   1 个在运行\n  work   Arch Linux     1 版\n$ ~ ";
    for (const bool dark : {false, true}) {
        for (const auto [name, size] : {std::pair{"pc", kWide}, std::pair{"phone", kPhone}}) {
            const bool phone = size.width < 720;
            Shown shown{size, {.device = {.luban = {"/nowhere/luban"}}, .touch = phone, .programs = false}, dark};
            const auto save = [&](std::string_view what) {
                shown.host.settle();
                (void)shown.host.save_png(dir / std::format("{}-{}-{}.png", name, what, dark ? "dark" : "light"));
            };
            Facts none;
            none.systems = *omui::parse_json(R"({"systems": []})");
            shown.tells(none);
            save("welcome");
            shown.app.shows("fish", "dev", said);
            shown.tells(answers::facts(false), "dev");
            save("terminal");
            shown.tells(answers::facts(true), "dev");
            save("asked");
            if (phone) {
                (void)shown.host.click("mui");
                save("panel");
                (void)shown.host.click("mui");
                shown.host.settle();
            }
            shown.tells(answers::facts(false), "dev");
            shown.goes("home");
            save("home");
            shown.goes("system");
            save("system");
            shown.goes("settings");
            save("settings");
        }
    }
}};
