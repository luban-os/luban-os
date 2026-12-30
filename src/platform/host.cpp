// A computer: the `luban` installed there, and the machine's own shell beside it.
module luban.os;

import std;
import mcpplibs.os.env;
import mcpplibs.os.fs;
import mcpplibs.os.platform;

namespace luban::os {

Device this_device() {
    Device out;
    if (const auto found = find_luban()) out.luban = {mcpplibs::os::fs::generic_utf8(*found)};
    out.shell = machine_shell();
    if constexpr (!mcpplibs::os::is_windows) out.sh = {"/bin/sh", "-c"};    // (Windows has no shell that reads these lines)
    if (const auto data = mcpplibs::os::env::get("XDG_DATA_HOME"); data && !data->empty()) out.work = mcpplibs::os::fs::from_utf8(*data) / "luban-os" / "work";
    else if (const auto home = mcpplibs::os::env::get("HOME")) out.work = mcpplibs::os::fs::from_utf8(*home) / ".local" / "share" / "luban-os" / "work";
    if (const auto image = mcpplibs::os::env::image()) offers_terminals(image->parent_path());
    // The package's own luban and xlings, where this machine has none and the person named none.
    if (const auto said = mcpplibs::os::env::get("LUBAN"); !said || said->empty())
        if (const auto image = mcpplibs::os::env::image()) {
            const auto home = mcpplibs::os::env::get("HOME");
            carries(out, image->parent_path(), home ? mcpplibs::os::fs::from_utf8(*home) : std::filesystem::path{});
        }
    return out;
}

namespace {
std::optional<Afloat> asked;
}
void floats(std::optional<Afloat> wanted) { asked = std::move(wanted); }
const std::optional<Afloat>& afloating() { return asked; }
bool may_float() { return false; }
void allow_floating() {}
void follows_network() {}  // the machine's own resolver

}  // namespace luban::os
