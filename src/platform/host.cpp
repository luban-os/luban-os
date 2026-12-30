// A computer: the `luban` installed there, and the machine's own shell beside it.
module luban.os;

import std;
import mcpplibs.os.fs;

namespace luban::os {

Device this_device() {
    Device out;
    if (const auto found = find_luban()) out.luban = {mcpplibs::os::fs::generic_utf8(*found)};
    out.shell = machine_shell();
    out.sh = {"/bin/sh", "-c"};
    return out;
}

}  // namespace luban::os
