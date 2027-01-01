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
luban::os::Facts facts_asking(std::string_view what);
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

void touches(Shown& shown, omui::PointerKind kind, omui::Point at) {
    omui::PointerEvent touch;
    touch.kind = kind;
    touch.position = at;
    touch.type = omui::PointerType::touch;
    touch.button = omui::MouseButton::left;
    touch.buttons = kind == omui::PointerKind::up ? 0 : 1;
    shown.host.step({touch});
}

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

UTest Pages__ACardIsInTheMiddleAndALongPageTakesTheWindow{"Pages.ACardIsInTheMiddleAndALongPageTakesTheWindow", tag{"pages"}, [] {
    Shown shown{kWide};
    shown.tells(answers::facts(true), "dev");
    shown.goes("home");
    const auto card = shown.host.bounds("card");
    expect(card.width < 500 && std::abs(card.center().x - kWide.width / 2) < 2 && std::abs(card.center().y - kWide.height / 2) < 30)
        << std::format("{},{} {}x{}", card.x, card.y, card.width, card.height);
    // Further in, the same surface: nothing closes on the way, and back comes to where it was.
    expect(fatal(shown.host.click("home.settings")));
    shown.host.settle();
    expect(shown.sees("settings.all"));
    expect(fatal(shown.host.click("settings.grants")));
    shown.host.settle();
    expect(shown.sees("grants.all") && shown.host.bounds("card").width > kWide.width - 40) << shown.host.bounds("card").width;
    expect(fatal(shown.host.click("card.back")));
    shown.host.settle();
    expect(shown.sees("settings.all") && shown.host.bounds("card").width < 500);
    expect(shown.app.troubles().empty()) << (shown.app.troubles().empty() ? "" : shown.app.troubles().front());
}};

UTest Pages__TheAvatarOpensACardAndEscapeClosesIt{"Pages.TheAvatarOpensACardAndEscapeClosesIt", tag{"pages"}, [] {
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
    // A request not read whole on the title bar is let through only where all of it is shown.
    shown.tells(answers::facts(true));
    expect(shown.app.face() == Face::looking && shown.sees("ask.more") && !shown.sees("ask.once"));
    expect(shown.host.click("ask.more"));
    shown.host.settle();
    expect(shown.sees("question.once"));
    shown.tells(answers::facts_asking("run make"));
    expect(fatal(shown.sees("ask.once"))) << "a short one is read whole";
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
    // Put away by a press beside it, and by Escape (Back, on a phone).
    for (const bool by_key : {false, true}) {
        expect(shown.host.click("mui"));
        shown.host.settle();
        expect(shown.sees("new.shell"));
        if (by_key) shown.host.key(omui::Key::escape);
        else touches(shown, omui::PointerKind::down, {40, 200}), touches(shown, omui::PointerKind::up, {40, 200});
        shown.host.settle();
        expect(!shown.sees("new.shell")) << (by_key ? "Escape" : "a press beside it");
    }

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
    shown.tells(answers::facts_asking("run make"));
    expect(shown.sees("mui.mark"));
    expect(shown.host.click("mui"));
    shown.host.settle();
    expect(shown.sees("ask.once") && shown.sees("ask.deny"));
    expect(shown.host.click("ask.once"));
    shown.host.settle(omui::seconds(0.2));
    expect(!shown.sees("new.shell")) << "an answer closes it";
}};

UTest Pages__AHeldMuiOpensHerOwnSettings{"Pages.AHeldMuiOpensHerOwnSettings", tag{"pages"}, [] {
    const auto kept = std::filesystem::temp_directory_path() / std::format("luban-os-mui-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    {
        Shown shown{kPhone, {.device = {.luban = {"/nowhere/luban"}, .phone = true}, .touch = true, .programs = false, .kept = kept}};
        shown.app.shows("sh", "", "$ ");
        shown.tells(answers::facts(false));
        const auto at = shown.host.bounds("mui");
        const omui::Point middle{at.x + at.width / 2, at.y + at.height / 2};
        const auto holds = [&](double seconds) {
            touches(shown, omui::PointerKind::down, middle);
            for (double held = 0; held < seconds; held += 0.05) shown.host.advance(omui::seconds(0.05));
            touches(shown, omui::PointerKind::up, middle);
        };
        // Let go while the ring runs: neither a tap nor a hold.
        holds(Floating::kRingAfter + Floating::kHold / 2);
        shown.host.settle();
        expect(!shown.sees("colour.ginger") && !shown.sees("new.shell")) << "nothing opened";
        holds(Floating::kRingAfter + Floating::kHold + 0.15);
        shown.host.settle();
        expect(shown.sees("colour.ginger") && shown.sees("float.desktop")) << "her settings";
        expect(!shown.sees("colour.night")) << "her night colours are her own in a dark appearance, not another";
        const auto after = shown.host.bounds("mui");
        expect(std::abs(after.x - at.x) < 1 && std::abs(after.y - at.y) < 1) << "she has not moved";
        // Put away, and held again at once: they open again.
        shown.host.key(omui::Key::escape);
        shown.host.advance(omui::seconds(0.02));
        holds(Floating::kRingAfter + Floating::kHold + 0.15);
        shown.host.settle();
        expect(shown.sees("colour.ginger")) << "held again as it closed";
        expect(!shown.sees("new.shell")) << "not the menu";
        expect(fatal(shown.host.click("colour.ginger")));
        expect(fatal(shown.host.click("float.desktop")));
        shown.host.settle();
    }
    const auto says = [&](std::string_view what) {
        std::string value;
        if (std::ifstream file{kept / what}; file) std::getline(file, value);
        return value;
    };
    expect(says("colouring") == "ginger") << says("colouring");
    expect(says("floating-desktop") == "off") << "on where nothing was said; the press turned it off";
    std::error_code ignored;
    std::filesystem::remove_all(kept, ignored);
}};

UTest Pages__OverOtherApplicationsSheIsTheSameCard{"Pages.OverOtherApplicationsSheIsTheSameCard", tag{"pages"}, [] {
    const auto kept = std::filesystem::temp_directory_path() / std::format("luban-os-over-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    {
        Shown shown{kPhone, {.device = {.luban = {"/nowhere/luban"}, .phone = true}, .touch = true, .programs = false, .kept = kept}};
        const auto& wanted = afloating();
        expect(fatal(wanted.has_value() && static_cast<bool>(wanted->card)));
        omui::Headless over{{.size = wanted->room, .background = omui::Color::transparent(), .theme = wanted->theme}};
        const float in = Floating::kSize / 6 + Floating::kSize;  // the round's window's margin, and the round
        auto card = wanted->card(over.runtime(), {wanted->room.width - in, wanted->room.height - in});
        over.settle();
        expect(card.open() && over.bounds("colour.ginger").width > 0 && over.bounds("afloat.off").width > 0);
        const auto all = over.bounds("afloat.all");
        expect(all.width > 0 && all.x >= 0 && all.right() <= wanted->room.width && all.y >= 0) << std::format("{},{} {}x{}", all.x, all.y, all.width, all.height);
        expect(all.bottom() <= wanted->room.height - in) << std::format("the card is beside her, she is where she was: {} against {}", all.bottom(), wanted->room.height - in);
        expect(fatal(over.click("colour.ginger")));
        over.settle();
        expect(card.open()) << "a colour taken leaves the card open";
        card.put_away();
        over.settle();
        expect(!card.open() && over.bounds("colour.ginger").width <= 0);
    }
    std::error_code ignored;
    std::filesystem::remove_all(kept, ignored);
}};

UTest Pages__APhoneChoosesWherePackagesComeFrom{"Pages.APhoneChoosesWherePackagesComeFrom", tag{"pages"}, [] {
    if (!std::filesystem::exists("/bin/sh")) return;
    const auto dir = std::filesystem::temp_directory_path() / std::format("luban-os-source-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    std::filesystem::create_directories(dir);
    // `--json run -- choose WHERE`: the mainland's is taken, the other refused.
    std::ofstream(dir / "luban.sh") << "case \"$2\" in\n  run) [ \"$5\" = CN ] || exit 1 ;;\n  events) sleep 5 ;;\n  *) echo '{}' ;;\nesac\n";
    std::ofstream(dir / "source") << "GLOBAL\n";
    const auto kept = [&] {
        std::string value;
        if (std::ifstream file{dir / "source"}; file) std::getline(file, value);
        return value;
    };
    {
        Shown shown{kPhone, {.device = {.luban = {"/bin/sh", (dir / "luban.sh").string()}, .phone = true, .package_source = dir / "source", .chooses_package_source = {"run", "--", "choose"}},
                             .touch = true, .programs = false}};
        shown.app.shows("sh", "", "$ ");
        shown.tells(answers::facts(false));
        expect(fatal(shown.host.click("mui")));
        shown.host.settle();
        expect(fatal(shown.host.click("to.settings")));
        shown.host.settle();
        const auto at = shown.host.bounds("settings.source.choose");
        expect(fatal(at.width > 0)) << "where packages come from, in the settings";
        const auto takes = [&](float along) {
            const omui::Point there{at.x + at.width * along, at.y + at.height / 2};
            touches(shown, omui::PointerKind::down, there);
            touches(shown, omui::PointerKind::up, there);
            shown.host.settle();
        };
        takes(0.25f);
        expect(shown.host.wait([&] { shown.host.settle(); return kept() == "CN"; })) << kept();
        expect(shown.app.troubles().empty()) << (shown.app.troubles().empty() ? "" : shown.app.troubles().front());
        takes(0.75f);
        expect(shown.host.wait([&] { shown.host.settle(); return !shown.app.troubles().empty(); })) << "what could not be set is said";
        expect(kept() == "CN") << "and the choice stays as it was: " << kept();
    }
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}};

UTest Pages__ANewTerminalIsGreeted{"Pages.ANewTerminalIsGreeted", tag{"pages"}, [] {
    Shown shown{kPhone, {.device = {.luban = {"/nowhere/luban"}, .phone = true}, .touch = true, .programs = false}};
    const std::string said = shown.app.welcome("main");
    expect(said.contains("Luban OS") && said.contains("xlings install") && said.contains("%s")) << said;
    expect(!said.contains("welcome_")) << "its words are the catalogue's";
    const std::string narrow = shown.app.welcome("main", false);
    expect(narrow.contains("Luban OS") && narrow.size() < said.size() && !narrow.contains("▀")) << "without her where it is narrow";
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
                const auto at = shown.host.bounds("mui");
                const omui::Point middle{at.x + at.width / 2, at.y + at.height / 2};
                touches(shown, omui::PointerKind::down, middle);
                for (double held = 0; held < Floating::kRingAfter + Floating::kHold / 2; held += 0.05) shown.host.advance(omui::seconds(0.05));
                (void)shown.host.save_png(dir / std::format("{}-holding-{}.png", name, dark ? "dark" : "light"));
                for (double held = 0; held < Floating::kHold; held += 0.05) shown.host.advance(omui::seconds(0.05));
                touches(shown, omui::PointerKind::up, middle);
                save("float");
                (void)shown.host.click("mui");
                shown.host.settle();
            }
            shown.tells(answers::facts(false), "dev");
            shown.goes("grants");
            save("grants");
            shown.goes("home");
            save("home");
            shown.goes("system");
            save("system");
            shown.goes("settings");
            save("settings");
        }
    }
}};

// The title bar stays usable while a card is open: each of its items turns to its page. A card closed by Esc opens again.
UTest Pages__TheBarTurnsTheCardFromPageToPage{"Pages.TheBarTurnsTheCardFromPageToPage", tag{"pages"}, [] {
    Shown shown{kWide};
    shown.tells(answers::facts(true), "dev");
    const auto opens = [&](std::string_view item, std::string_view page) {
        expect(fatal(shown.host.click(item))) << item;
        shown.host.settle();
        expect(shown.sees(std::format("{}.all", page))) << item;
    };
    opens("status.settings", "settings");
    opens("status.agents", "agents");
    opens("status.systems", "home");
    opens("top.avatar", "home");
    opens("status.settings", "settings");
    shown.host.key(omui::Key::escape);
    shown.host.settle();
    expect(!shown.sees("settings.all"));
    opens("status.agents", "agents");
}};

UTest Pages__APressOutsideTheCardClosesIt{"Pages.APressOutsideTheCardClosesIt", tag{"pages"}, [] {
    Shown shown{kWide};
    shown.tells(answers::facts(false));
    expect(shown.host.click("status.settings"));
    shown.host.settle();
    expect(fatal(shown.sees("settings.all")));
    expect(shown.host.click("status.settings.words") || shown.host.click("status.systems"));    // the bar turns it to another
    shown.host.settle();
    expect(shown.sees("home.all"));
    shown.host.click(omui::Point{30, kWide.height - 30});    // on the terminal, beside the card
    shown.host.settle();
    expect(!shown.sees("home.all")) << "a press outside closes it";
    expect(shown.host.click("top.avatar"));
    shown.host.settle();
    expect(shown.sees("home.all")) << "and it opens again";
}};
