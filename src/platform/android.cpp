// A phone: the package carries luban. Its runner and its terminal maker are native libraries, where alone Android
// starts files from; its images are one archive among the assets, unpacked into the application's directory the first
// time (and again when the package changes).
module luban.os;

import std;
import mcpplibs.os.fs;
import omui.host.android;

namespace luban::os {

Device this_device() {
    const omui::AndroidApplication app = omui::android_application();
    Device out;
    out.phone = true;
    out.sh = {"/system/bin/sh", "-c"};
    if (app.files.empty()) return out;

    const auto programs = app.files / "programs";
    const auto etc = app.files / "etc";
    const auto temporary = app.files / "tmp";
    std::error_code ignored;
    std::filesystem::create_directories(etc, ignored);
    std::filesystem::create_directories(temporary, ignored);
    // Where names are looked up: a Linux program reads it here (KAL_ETC), written from what Android says of the network.
    {
        std::ofstream names(etc / "resolv.conf", std::ios::trunc);
        for (const auto& server : app.name_servers) names << "nameserver " << server << '\n';
    }
    const auto text = [](const std::filesystem::path& path) { return mcpplibs::os::fs::generic_utf8(path); };
    out.environment = {{"HOME", text(app.files)}, {"KAL_ETC", text(etc)}, {"TMPDIR", text(temporary)}, {"LANG", "C.UTF-8"}};

    const auto runner = app.libraries / "libokrun.so";
    if (!std::filesystem::exists(runner)) return out;  // a package built without luban
    out.luban = {text(runner), text(programs / "luban.oke")};

    const std::string package = text(app.package);
    out.ready = programs / ".package";
    std::string unpacked;
    if (std::ifstream file{out.ready}; file) std::getline(file, unpacked);
    // What the first start does, shown in its terminal: the images unpacked, and xlings, which systems are made of,
    // installed into the application's own directory (both again with another package).
    const auto installed = app.files / ".xlings-installed";
    const bool stale = unpacked != package;
    if (stale) {
        std::filesystem::remove(out.ready, ignored);  // of the package before this one
        std::filesystem::remove(installed, ignored);
        const std::string at = shell_word(text(programs));
        out.prepare += std::format(
            "echo 'Unpacking Luban…'\n"
            "rm -rf {0} && mkdir -p {0}\n"
            "unzip -p {1} assets/luban/programs.tar | tar -x -f - -C {0}\n"
            "chmod +x {0}/machine/xlings/bin/xlings\n"
            "printf '%s\\n' {1} > {0}/.package\n",
            at, shell_word(package));
    }
    if (stale || !std::filesystem::exists(installed)) {
        // Said inside: `luban run` does not hand the outer environment on. Nobody is asked, so a version already there is
        // put in again and what was installed with it is kept.
        const std::string self_install =
            "XLINGS_NON_INTERACTIVE=1 " + shell_word(text(programs / "machine" / "xlings" / "bin" / "xlings")) + " self install </dev/null";
        out.prepare += std::format(
            "echo 'Installing xlings…'\n"
            "{0} {1} run -- /system/bin/sh -c {2}\n"
            ": > {3}\n",
            shell_word(text(runner)), shell_word(text(programs / "luban.oke")), shell_word(self_install), shell_word(text(installed)));
    }
    if (!out.prepare.empty()) out.prepare = "set -e\n" + out.prepare;
    return out;
}

}  // namespace luban::os
