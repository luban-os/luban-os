module luban.os;

import std;

namespace luban::os {

std::string shell_word(std::string_view word) {
    std::string out = "'";
    for (const char letter : word) {
        if (letter == '\'') out += "'\\''";
        else out += letter;
    }
    return out += '\'';
}

}  // namespace luban::os
