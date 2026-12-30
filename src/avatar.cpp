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

std::string_view colour_of_letter(char letter, bool dark) noexcept {
    switch (letter) {
        case 'o':
        case 'p': return dark ? "#05060a" : "#1e1b4b";
        case 'b': return dark ? "#8b85ff" : "#4f46e5";
        case 'l': return dark ? "#b4b0ff" : "#818cf8";
        case 'w': return "#ffffff";
        case 'k': return "#f9a8d4";
        default: return "#000000";
    }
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

omui::Element avatar_head(float size, Face face, bool dark) {
    // A cell a whole number of half points: squares meet without seams.
    const float cell = std::max(1.0f, std::floor(size / 16.0f * 2.0f) / 2.0f);
    const float head = cell * 16.0f;
    std::vector<omui::Element> squares;
    for (const char letter : kLetters) {
        auto data = avatar_squares(face, letter);
        if (data.empty()) continue;
        omui::PathOptions with;
        with.id = std::format("avatar.{}.{}", face_name(face), letter);
        with.d = std::move(data);
        with.fill = std::string(colour_of_letter(letter, dark));
        with.view_box = std::string("0 0 16 16");
        with.width = head;
        with.height = head;
        squares.push_back(omui::path(std::move(with)));
    }
    auto box = omui::stack({.id = "avatar.face", .width = head, .height = head}, std::move(squares));
    box.prop("motion", omui::Source(omui::Value(std::string("gather"))));
    return box;
}

omui::Element avatar(float size, Face face, bool dark) {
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
                       {omui::path(std::move(ring)), avatar_head(size * 0.76f, face, dark)});
}

std::string avatar_svg(Face face) {
    std::string out = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 100\">\n";
    out += std::format("  <path d=\"{}\" fill=\"#ffffff\" stroke=\"#1e1b4b\" stroke-width=\"5\"/>\n", kRing);
    out += "  <g transform=\"translate(18 18) scale(4)\" shape-rendering=\"crispEdges\">\n";
    for (const char letter : kLetters)
        if (const auto data = avatar_squares(face, letter); !data.empty()) out += std::format("    <path d=\"{}\" fill=\"{}\"/>\n", data, colour_of_letter(letter, false));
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
        if (const auto data = avatar_squares(face, letter); !data.empty()) out += std::format("    <path android:pathData=\"{}\" android:fillColor=\"{}\"/>\n", data, colour_of_letter(letter, false));
    out += "  </group>\n</vector>\n";
    return out;
}

}  // namespace luban::os
