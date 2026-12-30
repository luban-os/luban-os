// An ok image's system makes no pseudo-terminal: the package's openhal-terminal does (openhal §10.7), one program for
// each terminal, on a router of the application's own that runs while the application does.
module luban.os;

import std;
import luban.xbus.router;
import mcpplibs.os.env;
import mcpplibs.os.fs;
import openhal.terminal.pty.session;

namespace luban::os {

namespace {

namespace xbus = luban::xbus;

// The router, at a socket of this process's own, until the process ends.
class Bus {
public:
    explicit Bus(std::filesystem::path socket)
        : socket_(std::move(socket)),
          router_({.root = "host/luban-os", .listen = {{"unix", mcpplibs::os::fs::generic_utf8(socket_)}}, .permissions = xbus::Permissions::all()}) {}
    ~Bus() {
        stop_ = true;
        if (thread_.joinable()) thread_.join();
        std::error_code ignored;
        std::filesystem::remove(socket_, ignored);
    }
    bool up() {
        if (!router_.listen()) return false;
        thread_ = std::thread([this] { router_.run(stop_); });
        return true;
    }

private:
    std::filesystem::path socket_;
    xbus::Router          router_;    // (only its user's programs reach it: not `shared`)
    std::atomic<bool>     stop_ { false };
    std::thread           thread_;
};

}  // namespace

void offers_terminals(const std::filesystem::path& beside) {
    static std::unique_ptr<Bus> bus;
    if (bus) return;
    std::filesystem::path maker;
    std::error_code       ignored;
    for (const auto* const name : {"openhal-terminal", "openhal-terminal.exe"})
        if (const auto carried = beside / "luban" / "bin" / name; maker.empty() && std::filesystem::exists(carried, ignored)) maker = carried;
    if (maker.empty())
        if (const auto found = mcpplibs::os::env::find_executable("openhal-terminal")) maker = *found;
    if (maker.empty()) return;    // a terminal then says that none can be made
    // Short: a socket's name has little room.
    const auto runtime = mcpplibs::os::env::get("XDG_RUNTIME_DIR");
    const auto under = runtime && !runtime->empty() ? mcpplibs::os::fs::from_utf8(*runtime) : std::filesystem::temp_directory_path(ignored);
    const auto socket = under / std::format("luban-os-{:08x}.sock", std::random_device{}());
    bus = std::make_unique<Bus>(socket);
    if (!bus->up()) return bus.reset();
    openhal::terminal::pty::given({.maker = maker, .router = mcpplibs::os::fs::generic_utf8(socket)});
}

}  // namespace luban::os
