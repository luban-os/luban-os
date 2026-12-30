import std;
import omui;
import mcpplibs.os.env;
import luban.os;

namespace {

// Where the person's choices are kept: the configuration directory's, where there is one; on a phone, its own.
std::optional<std::filesystem::path> kept_in(const luban::os::Device& device) {
    for (const auto& [name, value] : device.environment)
        if (name == "HOME" && value) return std::filesystem::path(*value) / ".config" / "luban-os";
    if (const auto config = mcpplibs::os::env::get("XDG_CONFIG_HOME"); config && !config->empty()) return std::filesystem::path(*config) / "luban-os";
    if (const auto home = mcpplibs::os::env::get("HOME"); home && !home->empty()) return std::filesystem::path(*home) / ".config" / "luban-os";
    return std::nullopt;
}

}  // namespace

int main(int argc, char** argv) {
    luban::os::Options options;
    options.device = luban::os::this_device();
    options.kept = kept_in(options.device);
    luban::os::App app(std::move(options));
    return omui::run(app.spec(), argc, argv);
}
