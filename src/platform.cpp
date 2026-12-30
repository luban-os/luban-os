module luban.os;

import std;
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
    if (!carried || std::filesystem::exists(installed, ignored)) return;
    device.ready = installed;
    // Seen in the first terminal, where what xlings says is read; nobody is asked.
    const std::string program = mcpplibs::os::fs::generic_utf8(*carried);
    // (cmd's `set` and `&&` as words of their own: a path with spaces is quoted by whoever starts it, and nothing inside.)
    if (device.sh.empty()) device.install = {"cmd.exe", "/d", "/c", "set", "XLINGS_NON_INTERACTIVE=1&&", program, "self", "install"};
    else device.prepare = std::format("set -e\necho 'Installing xlings…'\nXLINGS_NON_INTERACTIVE=1 {} self install </dev/null\n", shell_word(program));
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
