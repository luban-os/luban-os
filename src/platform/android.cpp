// A phone: the package carries luban. Its runner and its terminal maker are native libraries, where alone Android
// starts files from; its images are one archive among the assets, unpacked into the application's directory the first
// time (and again when the package changes).
module luban.os;

import std;
import mcpplibs.os.fs;
import omui;
import omui.host.android;

namespace luban::os {
namespace {

// Where names are looked up: a Linux program reads it here (KAL_ETC), written from what Android says of the network.
void looks_names_up(const std::filesystem::path& etc, const std::vector<std::string>& servers) {
    std::ofstream names(etc / "resolv.conf", std::ios::trunc);
    for (const auto& server : servers) names << "nameserver " << server << '\n';
}

}  // namespace

namespace {
std::optional<Afloat> asked;
}
void floats(std::optional<Afloat> wanted) {
    asked = std::move(wanted);
    if (!asked) return omui::android_overlay(std::nullopt);
    const auto card = [opens = asked->card](omui::Runtime& on, omui::Point round) {
        auto opened = opens(on, round);
        return omui::AndroidCard{std::move(opened.open), std::move(opened.put_away)};
    };
    omui::android_overlay(omui::AndroidOverlay{.size = Floating::kSize, .face = asked->face, .card = card, .card_room = asked->room, .theme = asked->theme});
}
const std::optional<Afloat>& afloating() { return asked; }
bool may_float() { return omui::android_may_overlay(); }
void allow_floating() { omui::android_allow_overlay(); }

void follows_network() {
    const auto files = omui::android_application().files;
    if (files.empty()) return;
    omui::android_on_network([etc = files / "etc"](std::vector<std::string> servers) { looks_names_up(etc, servers); });
}

Device this_device() {
    const omui::AndroidApplication app = omui::android_application();
    Device out;
    out.phone = true;
    out.sh = {"/system/bin/sh", "-c"};
    if (app.files.empty()) return out;

    const auto programs = app.files / "programs";
    const auto etc = app.files / "etc";
    const auto temporary = app.files / "tmp";
    out.work = app.files / "work";
    std::error_code ignored;
    std::filesystem::create_directories(etc, ignored);
    std::filesystem::create_directories(temporary, ignored);
    looks_names_up(etc, app.name_servers);
    const auto text = [](const std::filesystem::path& path) { return mcpplibs::os::fs::generic_utf8(path); };
    out.environment = {{"HOME", text(app.files)}, {"KAL_ETC", text(etc)}, {"TMPDIR", text(temporary)}, {"LANG", "C.UTF-8"}};

    const auto runner = app.libraries / "libokrun.so";
    if (!std::filesystem::exists(runner)) return out;  // a package built without luban
    out.luban = {text(runner), text(programs / "luban.oke")};

    const std::string package = text(app.package);
    // Ready once every step below is done, and said of the package it was done for.
    out.ready = app.files / ".ready";
    const auto unpacked = programs / ".package";
    std::string done_for;
    if (std::ifstream file{out.ready}; file) std::getline(file, done_for);
    // Packages come from the nearer mirror: the mainland's by the device's time zone or language until the person chooses.
    // xlings is told from a run of luban's in no system, where it is the owner's.
    out.package_source = app.files / "package-source";
    out.chooses_package_source = {"run", "--", "/system/bin/sh", "-c",
                          shell_word(text(app.files / ".xlings" / "bin" / "xlings")) + " config --mirror \"$1\" </dev/null", "sh"};

    // What the first start does, shown in its terminal: the images unpacked, and xlings, which systems are made of,
    // installed into the application's own directory (both again with another package). Each step looks whether it is
    // already done, so a start that was cut short goes on where it stopped.
    std::string steps;
    if (done_for != package) {
        std::filesystem::remove(out.ready, ignored);  // of the package before this one
        steps += std::format(
            "if [ \"$(cat {2} 2>/dev/null)\" != {1} ]; then\n"
            "echo 'Unpacking Luban…'\n"
            "rm -rf {0} && mkdir -p {0}\n"
            "unzip -p {1} assets/luban/programs.tar | tar -x -f - -C {0}\n"
            "chmod +x {0}/machine/xlings/bin/xlings\n"
            "printf '%s\\n' {1} > {2}\n"
            "fi\n",
            shell_word(text(programs)), shell_word(package), shell_word(text(unpacked)));
        // Said inside: `luban run` does not hand the outer environment on. Nobody is asked, so a version already there is
        // put in again and what was installed with it is kept.
        const std::string self_install =
            "XLINGS_NON_INTERACTIVE=1 " + shell_word(text(programs / "machine" / "xlings" / "bin" / "xlings")) + " self install </dev/null";
        steps += std::format(
            "if [ \"$(cat {3} 2>/dev/null)\" != {4} ]; then\n"
            "echo 'Installing xlings…'\n"
            "{0} {1} run -- /system/bin/sh -c {2} > {5} 2>&1 || {{ cat {5}; exit 1; }}\n",  // (said only where it fails)
            shell_word(text(runner)), shell_word(text(programs / "luban.oke")), shell_word(self_install), shell_word(text(out.ready)),
            shell_word(package), shell_word(text(temporary / "xlings-install.log")));
        // (A mirror that could not be set does not stop the first start.)
        std::string choose;
        for (const auto& word : out.chooses_package_source) choose += " " + shell_word(word);
        steps += std::format(
            "source=$(cat {0} 2>/dev/null || :)\n"
            "[ -n \"$source\" ] || case \"$(getprop persist.sys.timezone) $(getprop persist.sys.locale) $(getprop ro.product.locale)\" in\n"
            "*Asia/Shanghai*|*Asia/Chongqing*|*Asia/Urumqi*|*zh-CN*|*zh-Hans-CN*) source=CN ;;\n"
            "*) source=GLOBAL ;;\n"
            "esac\n"
            "{1} {2}{3} \"$source\" >> {4} 2>&1 && printf '%s\\n' \"$source\" > {0}\n",
            shell_word(text(out.package_source)), shell_word(text(runner)), shell_word(text(programs / "luban.oke")), choose,
            shell_word(text(temporary / "xlings-install.log")));
        steps += std::format("printf '%s\\n' {0} > {1}\nfi\n", shell_word(package), shell_word(text(out.ready)));
    }
    if (!steps.empty()) out.prepare = "set -e\n" + one_at_a_time(app.files / ".preparing", steps);
    return out;
}

}  // namespace luban::os
