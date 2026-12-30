import std;
import omui;
import mcpplibs.os.env;
import luban.os;

namespace {

// Where the person's choice of appearance is kept: the configuration directory's, where there is one.
std::optional<std::filesystem::path> kept_in() {
    if (const auto config = mcpplibs::os::env::get("XDG_CONFIG_HOME"); config && !config->empty()) return std::filesystem::path(*config) / "luban-os" / "look";
    if (const auto home = mcpplibs::os::env::get("HOME"); home && !home->empty()) return std::filesystem::path(*home) / ".config" / "luban-os" / "look";
    return std::nullopt;
}

}  // namespace

int main(int argc, char** argv) {
    luban::os::Options options;
    options.luban = luban::os::find_luban();
    // A phone's shape is chosen before the window is (its bar is in the application's description): every Android
    // process has ANDROID_ROOT in its environment.
    options.touch = mcpplibs::os::env::get("ANDROID_ROOT").has_value();
    options.kept = kept_in();
    luban::os::App app(std::move(options));
    return omui::run(app.spec(), argc, argv);
}
