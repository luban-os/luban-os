module luban.os;

import std;
import omui.core;
import omui.view;
import omui.ui.base;

namespace luban::os {
namespace {

using Picture = std::array<std::string_view, 16>;

// The brand's sprite `head16`: '.' nothing, o outline, b body, l light, w white, p pupil, k blush.
constexpr Picture kResting{"................", "...o........o...", "..oko......oko..", "..obko....okbo..",
                           ".obbbooooooobbbo", ".obbbbbbbbbbbbbo", "obblbbbbbbbbblbo", "obbpwbbbbbbpwbbo",
                           "obbppbbbbbbppbbo", "obkbbbobbobbbkbo", "obbbbbboobbbbbbo", ".obbbbbbbbbbbbo.",
                           ".obbbbbbbbbbbbo.", "..oobbbbbbbboo..", "....oooooooo....", "................"};
constexpr Picture kLooking{"................", "...o........o...", "..oko......oko..", "..obko....okbo..",
                           ".obbbooooooobbbo", ".obbbbbbbbbbbbbo", "obblbbbbbbbbblbo", "obbbpwbbbbbbpwbo",
                           "obbbppbbbbbbppbo", "obkbbbobbobbbkbo", "obbbbbboobbbbbbo", ".obbbbbbbbbbbbo.",
                           ".obbbbbbbbbbbbo.", "..oobbbbbbbboo..", "....oooooooo....", "................"};
constexpr Picture kGlad{"................", "...o........o...", "..oko......oko..", "..obko....okbo..",
                        ".obbbooooooobbbo", ".obbbbbbbbbbbbbo", "obblbbbbbbbbblbo", "obbbpbbbbbbbpbbo",
                        "obbpbpbbbbbpbpbo", "obkbbbobbobbbkbo", "obbbbbboobbbbbbo", ".obbbbbbbbbbbbo.",
                        ".obbbbbbbbbbbbo.", "..oobbbbbbbboo..", "....oooooooo....", "................"};
constexpr Picture kAsleep{"................", "................", "................", "................",
                          "................", "...o.........o..", "..oko.......oko.", ".obbbooooooobbbo",
                          "obbbbbbbbbbbbbbo", "obbppbbbbbppbbbo", "obkbbbobbobbbkbo", "obbbbbboobbbbbbo",
                          ".obbbbbbbbbbbbbo", "..oobbbbbbbbbbo.", "....oooooooooo..", "................"};

constexpr const Picture& picture(Face face) noexcept {
    switch (face) {
        case Face::looking: return kLooking;
        case Face::glad: return kGlad;
        case Face::asleep: return kAsleep;
        case Face::resting: break;
    }
    return kResting;
}

constexpr std::string_view kLetters = "oblwpk";

// The colourings of the brand's figure of Mui (omui.ui.figure), by the parts the head has.
struct Coat {
    std::string_view name, line, coat, light, glint, eyes, ears, cheeks, mouth, muzzle;  // muzzle: empty, the coat's
};
constexpr std::array<Coat, 7> kCoats{{
    {"own", "#1e1b4b", "#4f46e5", "#818cf8", "#ffffff", "#1e1b4b", "#f9a8d4", "#f9a8d4", "#1e1b4b", ""},
    {"night", "#05060a", "#8b85ff", "#b4b0ff", "#ffffff", "#05060a", "#f9a8d4", "#f9a8d4", "#05060a", ""},
    {"cream", "#1e1b4b", "#f6f1e7", "#ffffff", "#ffffff", "#1e1b4b", "#f9a8d4", "#f9a8d4", "#1e1b4b", ""},
    {"black_white", "#07080b", "#22252e", "#4a5060", "#ffffff", "#a5e3ff", "#8d97aa", "#3b404d", "#07080b", "#f1f4f9"},
    {"black", "#050608", "#1d2027", "#454b5a", "#7dd3fc", "#eef4ff", "#6b7385", "#363b47", "#aab3c5", ""},
    {"white", "#0b0c10", "#f3f5f9", "#ffffff", "#7dd3fc", "#0b0c10", "#23262f", "#d5dbe6", "#0b0c10", ""},
    {"ginger", "#451a03", "#f59e42", "#fcd29f", "#ffffff", "#451a03", "#fda4af", "#fda4af", "#451a03", ""},
}};

// `own` follows the appearance: the brand's by day, its night colours on a dark ground.
const Coat& coat_of(std::string_view colouring, bool dark) noexcept {
    const auto found = std::ranges::find(kCoats, colouring, &Coat::name);
    const std::size_t at = found == kCoats.end() ? 0 : static_cast<std::size_t>(found - kCoats.begin());
    return kCoats[at == 0 && dark ? 1 : at];
}

std::string_view colour_of_letter(char letter, const Coat& coat) noexcept {
    switch (letter) {
        case 'o': return coat.line;
        case 'b': return coat.coat;
        case 'l': return coat.light;
        case 'w': return coat.glint;
        case 'p': return coat.eyes;
        case 'k': return coat.ears;
        case 'c': return coat.cheeks;
        case 'm': return coat.mouth;
        case 'z': return coat.muzzle;
        default: return "#000000";
    }
}

// The cells of the sprite that are the cheeks ('c': the blush under the eyes), the mouth ('m': the line inside the face,
// under them) or the muzzle about it ('z'), which a colouring may paint apart from the ears, the outline and the coat.
std::string marked_squares(Face face, char mark) {
    std::string out;
    const auto& rows = picture(face);
    for (std::size_t y = 8; y < rows.size(); ++y)
        for (std::size_t x = 0; x < rows[y].size(); ++x) {
            const bool is = mark == 'c' ? rows[y][x] == 'k'
                          : mark == 'm' ? rows[y][x] == 'o' && y <= 11 && x >= 5 && x <= 10
                                        : rows[y][x] == 'b' && y >= 9 && y <= 12 && x >= 5 && x <= 10;
            if (is) out += std::format("M{} {}h1v1h-1Z", x, y);
        }
    return out;
}

constexpr std::string_view kRing = "M50 3A47 47 0 1 1 50 97A47 47 0 1 1 50 3Z";

}  // namespace

std::string_view face_name(Face face) noexcept {
    switch (face) {
        case Face::looking: return "looking";
        case Face::glad: return "glad";
        case Face::asleep: return "asleep";
        case Face::resting: break;
    }
    return "resting";
}

Face face_of(std::string_view name) noexcept {
    for (const auto face : {Face::looking, Face::glad, Face::asleep})
        if (name == face_name(face)) return face;
    return Face::resting;
}

std::string avatar_squares(Face face, char letter) {
    std::string out;
    const auto& rows = picture(face);
    for (std::size_t y = 0; y < rows.size(); ++y) {
        const auto row = rows[y];
        for (std::size_t x = 0; x < row.size();) {
            if (row[x] != letter) {
                ++x;
                continue;
            }
            std::size_t end = x + 1;
            while (end < row.size() && row[end] == letter) ++end;
            out += std::format("M{} {}h{}v1h-{}Z", x, y, end - x, end - x);
            x = end;
        }
    }
    return out;
}

std::vector<std::string> avatar_blocks(Face face, bool dark, std::string_view colouring) {
    const Coat& coat = coat_of(colouring, dark);
    const auto& rows = picture(face);
    // A cell's colour, its marks as `marked_squares` has them; none where the picture is clear.
    const auto at = [&](std::size_t x, std::size_t y) -> std::string_view {
        const char letter = rows[y][x];
        if (letter == '.') return {};
        const bool within = x >= 5 && x <= 10;
        if (y >= 8 && letter == 'k') return coat.cheeks;
        if (y >= 8 && y <= 11 && within && letter == 'o') return coat.mouth;
        if (y >= 9 && y <= 12 && within && letter == 'b' && !coat.muzzle.empty()) return coat.muzzle;
        return colour_of_letter(letter, coat);
    };
    const auto ink = [](int layer, std::string_view hex) {
        const auto part = [&](std::size_t i) {
            int value = 0;
            std::from_chars(hex.data() + 1 + i * 2, hex.data() + 3 + i * 2, value, 16);
            return value;
        };
        return std::format("\x1b[{};2;{};{};{}m", layer, part(0), part(1), part(2));
    };
    std::vector<std::string> out;
    for (std::size_t y = 1; y + 1 < rows.size(); y += 2) {  // (the picture's first and last rows are clear)
        std::string line;
        for (std::size_t x = 0; x < rows[y].size(); ++x) {
            const auto top = at(x, y), below = at(x, y + 1);
            if (top.empty() && below.empty()) line += ' ';
            else if (top.empty()) line += ink(38, below) + "▄";
            else line += ink(38, top) + (below.empty() ? std::string{} : ink(48, below)) + "▀";
            line += "\x1b[0m";
        }
        out.push_back(std::move(line));
    }
    return out;
}

std::span<const std::string_view> colourings() noexcept {
    // (`night` is not one to take: it is what `own` is in a dark appearance, and the two would be twins there.)
    static constexpr auto names = [] {
        std::array<std::string_view, kCoats.size() - 1> out{};
        std::size_t n = 0;
        for (const Coat& coat : kCoats)
            if (coat.name != "night") out[n++] = coat.name;
        return out;
    }();
    return names;
}

omui::Element avatar_head(float size, Face face, bool dark, std::string_view colouring) {
    const Coat& coat = coat_of(colouring, dark);
    // A cell a whole number of half points: squares meet without seams.
    const float cell = std::max(1.0f, std::floor(size / 16.0f * 2.0f) / 2.0f);
    const float head = cell * 16.0f;
    std::vector<omui::Element> squares;
    for (const char letter : std::string_view("oblwpkzcm")) {
        auto data = letter == 'c' || letter == 'm' || letter == 'z' ? marked_squares(face, letter) : avatar_squares(face, letter);
        if (data.empty() || colour_of_letter(letter, coat).empty()) continue;
        omui::PathOptions with;
        with.id = std::format("avatar.{}.{}", face_name(face), letter);
        with.d = std::move(data);
        with.fill = std::string(colour_of_letter(letter, coat));
        with.view_box = std::string("0 0 16 16");
        with.width = head;
        with.height = head;
        squares.push_back(omui::path(std::move(with)));
    }
    auto box = omui::stack({.id = "avatar.face", .width = head, .height = head}, std::move(squares));
    box.prop("motion", omui::Source(omui::Value(std::string("gather"))));
    return box;
}

omui::Element avatar(float size, Face face, bool dark, std::string_view colouring) {
    omui::PathOptions ring;
    ring.id = "avatar.ring";
    ring.d = std::string(kRing);
    ring.fill = std::string(dark ? "#e9e7f5" : "#ffffff");
    ring.stroke = std::string(dark ? "#8b85ff" : "#1e1b4b");
    ring.stroke_width = 5.0;
    ring.view_box = std::string("0 0 100 100");
    ring.width = size;
    ring.height = size;
    return omui::stack({.id = "avatar", .width = size, .height = size, .justify = "center", .align = "center", .shrink = 0.0f, .label = "Mui"},
                       {omui::path(std::move(ring)), avatar_head(size * 0.76f, face, dark, colouring)});
}

std::string avatar_svg(Face face) {
    std::string out = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">\n";
    out += std::format("  <path d=\"{}\" fill=\"#ffffff\" stroke=\"#1e1b4b\" stroke-width=\"5\"/>\n", kRing);
    out += "  <g transform=\"translate(18 18) scale(4)\" shape-rendering=\"crispEdges\">\n";
    for (const char letter : kLetters)
        if (const auto data = avatar_squares(face, letter); !data.empty()) out += std::format("    <path d=\"{}\" fill=\"{}\"/>\n", data, colour_of_letter(letter, kCoats[0]));
    out += "  </g>\n</svg>\n";
    return out;
}

std::string avatar_drawable(Face face) {
    std::string out = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
                      "<vector xmlns:android=\"http://schemas.android.com/apk/res/android\" android:width=\"48dp\" android:height=\"48dp\"\n"
                      "    android:viewportWidth=\"100\" android:viewportHeight=\"100\">\n";
    out += std::format("  <path android:pathData=\"{}\" android:fillColor=\"#ffffff\" android:strokeColor=\"#1e1b4b\" android:strokeWidth=\"5\"/>\n", kRing);
    out += "  <group android:translateX=\"18\" android:translateY=\"18\" android:scaleX=\"4\" android:scaleY=\"4\">\n";
    for (const char letter : kLetters)
        if (const auto data = avatar_squares(face, letter); !data.empty()) out += std::format("    <path android:pathData=\"{}\" android:fillColor=\"{}\"/>\n", data, colour_of_letter(letter, kCoats[0]));
    out += "  </group>\n</vector>\n";
    return out;
}

}  // namespace luban::os
