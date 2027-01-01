module luban.os;

import std;
import mcpplibs.os.env;
import mcpplibs.os.fs;
import mcpplibs.os.platform;

namespace luban::os {

void carries(Device& device, const std::filesystem::path& beside, const std::filesystem::path& home) {
    std::error_code ignored;
    // Beside the application; in a macOS bundle the files are in its Resources.
    const auto ours = [&](std::string_view of) -> std::optional<std::filesystem::path> {
        for (const auto& at : {beside, beside.parent_path() / "Resources"})
            if (auto program = at / of / "bin" / std::format("{}{}", of, mcpplibs::os::is_windows ? ".exe" : ""); std::filesystem::exists(program, ignored))
                return program;
        return std::nullopt;
    };
    if (device.luban.empty())
        if (const auto program = ours("luban")) device.luban = {mcpplibs::os::fs::generic_utf8(*program)};
    if (device.luban.empty() || home.empty()) return;
    const auto installed = home / ".xlings" / "bin" / (mcpplibs::os::is_windows ? "xlings.exe" : "xlings");
    const auto carried = ours("xlings");
    // An install of ours that did not finish leaves `installing`: it is done again.
    const auto installing = home / ".luban-os-installing", done = home / ".luban-os-installed";
    if (!carried || (std::filesystem::exists(installed, ignored) && !std::filesystem::exists(installing, ignored))) return;
    device.ready = installed;
    // Seen in the first terminal, where what xlings says is read; nobody is asked.
    const std::string program = mcpplibs::os::fs::generic_utf8(*carried);
    // (cmd's `set` and `&&` as words of their own: a path with spaces is quoted by whoever starts it, and nothing inside.)
    if (device.sh.empty()) device.install = {"cmd.exe", "/d", "/c", "set", "XLINGS_NON_INTERACTIVE=1&&", program, "self", "install"};
    else {
        device.ready = done;    // (written after the last step, not by the first file xlings puts there)
        std::filesystem::remove(done, ignored);
        const auto word = [](const std::filesystem::path& path) { return shell_word(mcpplibs::os::fs::generic_utf8(path)); };
        device.prepare = "set -e\n" + one_at_a_time(home / ".luban-os-preparing",
            std::format("if [ ! -e {2} ]; then\n: > {1}\necho 'Installing xlings…'\nXLINGS_NON_INTERACTIVE=1 {0} self install </dev/null\n: > {2}\nrm -f {1}\nfi\n",
                        shell_word(program), word(installing), word(done)));
    }
}

std::string one_at_a_time(const std::filesystem::path& lock, std::string_view body) {
    // A holder that is gone (its terminal closed, the application killed) holds nothing.
    return std::format(R"sh(lock={0}
waited=0
until mkdir "$lock" 2>/dev/null; do
  holder=$(cat "$lock/pid" 2>/dev/null) || holder=
  if [ -n "$holder" ] && ! kill -0 "$holder" 2>/dev/null; then rm -rf "$lock"; continue; fi
  waited=$((waited+1))
  if [ -z "$holder" ] && [ "$waited" -ge 5 ]; then rm -rf "$lock"; continue; fi
  if [ "$waited" -eq 1 ]; then echo 'Waiting for the setup in another terminal…'; fi
  sleep 1
done
echo $$ > "$lock/pid"
trap 'rm -rf "$lock"' EXIT
{1}rm -rf "$lock"
trap - EXIT
)sh", shell_word(mcpplibs::os::fs::generic_utf8(lock)), body);
}

std::string home_directory() {
    for (const auto* const name : {"HOME", "USERPROFILE"})
        if (const auto said = mcpplibs::os::env::get(name); said && !said->empty()) return *said;
    return {};
}

std::string shell_word(std::string_view word) {
    std::string out = "'";
    for (const char letter : word) {
        if (letter == '\'') out += "'\\''";
        else out += letter;
    }
    return out += '\'';
}

}  // namespace luban::os
