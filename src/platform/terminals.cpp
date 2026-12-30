// A system that makes its own pseudo-terminals: nothing is to be offered.
module luban.os;

import std;

namespace luban::os {

void offers_terminals(const std::filesystem::path&) {}

}  // namespace luban::os
