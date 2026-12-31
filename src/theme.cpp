module luban.os;

import std;
import omui.core;
import omui.view;

namespace luban::os {

omui::Theme brand_theme(bool dark) {
    omui::Theme theme = dark ? omui::Theme::dark_theme() : omui::Theme::light();
    const auto set = [&](std::string_view token, std::uint32_t rgb) { theme.colors[std::string(token)] = omui::Color::hex(rgb); };
    if (dark) {
        set("background", 0x13121f), set("surface", 0x1a1930), set("surface_variant", 0x23213d), set("surface_pressed", 0x2d2b4c);
        set("text", 0xe9e7f5), set("text_muted", 0x9b98bd), set("border", 0x2c2a47), set("border_strong", 0x403d63);
        set("accent", 0x8b85ff), set("accent_hover", 0xa29dff), set("accent_pressed", 0x6d66f0), set("on_accent", 0x0d0c17), set("accent_subtle", 0x2e2a6b);
        theme.colors["glass"] = omui::Color::hex(0x23213d).with_alpha(0.55f), theme.colors["glass_edge"] = omui::Color::hex(0xffffff).with_alpha(0.16f);
    } else {
        set("background", 0xfaf9f6), set("surface", 0xffffff), set("surface_variant", 0xf0eee9), set("surface_pressed", 0xe4e1da);
        set("text", 0x1e1b4b), set("text_muted", 0x6b6890), set("border", 0xe5e2da), set("border_strong", 0xcbd5e1);
        set("accent", 0x4f46e5), set("accent_hover", 0x4338ca), set("accent_pressed", 0x3730a3), set("on_accent", 0xffffff), set("accent_subtle", 0xe7e5fb);
        theme.colors["glass"] = omui::Color::hex(0xffffff).with_alpha(0.50f), theme.colors["glass_edge"] = omui::Color::hex(0x1e1b4b).with_alpha(0.12f);
    }
    return theme;
}

omui::Theme bar_theme(bool dark) {
    omui::Theme theme = brand_theme(true);    // light on deep
    const auto set = [&](std::string_view token, std::uint32_t rgb) { theme.colors[std::string(token)] = omui::Color::hex(rgb); };
    // `surface_variant` is the strip itself; the rest is what lies on it: hover, menus, the question's pill.
    set("surface_variant", dark ? 0x312e81 : 0x1e1b4b), set("surface", dark ? 0x3d3a92 : 0x2c2960), set("surface_pressed", dark ? 0x4540a0 : 0x383477);
    set("text", 0xf1f0ff), set("text_muted", 0xbab7e8), set("border", 0x3d3a92), set("border_strong", 0x524eae);
    return theme;
}

namespace {
// `theme` with `rgb` under the pointer.
omui::Theme lit(omui::Theme theme, std::uint32_t rgb) {
    theme.colors["surface_pressed"] = omui::Color::hex(rgb);
    return theme;
}
}  // namespace

omui::Theme shown_tab_theme(bool dark) {
    omui::Theme theme = brand_theme(dark);
    theme.colors["surface_pressed"] = theme.colors["background"];
    return theme;
}
omui::Theme shown_close_theme(bool dark) { return lit(brand_theme(dark), dark ? 0x3b3868 : 0xdcd8f0); }
omui::Theme bar_close_theme(bool dark) { return lit(bar_theme(dark), dark ? 0x6a64c8 : 0x5a54ae); }

}  // namespace luban::os
