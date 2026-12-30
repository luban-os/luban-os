module luban.os;

import std;
import mcpplibs.os.fs;

namespace luban::os {

void carries(Device& device, const std::filesystem::path& beside, const std::filesystem::path& home) {
    std::error_code ignored;
    if (const auto luban = beside / "luban" / "bin" / "luban"; std::filesystem::exists(luban, ignored))
        device.luban = {mcpplibs::os::fs::generic_utf8(luban)};
    const auto carried = beside / "xlings" / "bin" / "xlings";
    const auto installed = home / ".xlings" / "bin" / "xlings";
    if (device.luban.empty() || home.empty() || !std::filesystem::exists(carried, ignored) || std::filesystem::exists(installed, ignored)) return;
    device.ready = installed;
    // Seen in the first terminal, where what xlings says is read; nobody is asked.
    device.prepare = std::format("set -e\necho 'Installing xlings…'\nXLINGS_NON_INTERACTIVE=1 {} self install </dev/null\n",
                                 shell_word(mcpplibs::os::fs::generic_utf8(carried)));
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
