// The avatar: the brand's pixel picture of Mui's head (16 × 16), a vector square a cell, in a plain circle. It is
// the application's logo, and it shows the state.
export module luban.os:avatar;

import std;
import omui.view;

export namespace luban::os {

enum class Face { resting, looking, glad, asleep };

[[nodiscard]] std::string_view face_name(Face face) noexcept;
[[nodiscard]] Face face_of(std::string_view name) noexcept;

// The squares of one letter of the picture as SVG path data, in cells: a run of a row is one rectangle.
[[nodiscard]] std::string avatar_squares(Face face, char letter);

// The colourings Mui may be shown in, the brand figure's: `own` first, which follows the appearance (the figure's
// night colours on a dark ground).
[[nodiscard]] std::span<const std::string_view> colourings() noexcept;

// The picture in a circle of `size` points; `dark` takes the night colours of `own`.
[[nodiscard]] omui::Element avatar(float size, Face face, bool dark, std::string_view colouring = "own");
// The head alone, without the circle: the title bar's.
[[nodiscard]] omui::Element avatar_head(float size, Face face, bool dark, std::string_view colouring = "own");

// The head in a terminal's cells, two of its cells above one another in each (▀ ▄): the lines of it, 16 columns wide,
// coloured as `colouring` is.
[[nodiscard]] std::vector<std::string> avatar_blocks(Face face, bool dark, std::string_view colouring = "own");

// The same as a standalone SVG of 100 × 100: the icon of the packages.
[[nodiscard]] std::string avatar_svg(Face face = Face::resting);
// … and as an Android vector drawable: the launcher's icon.
[[nodiscard]] std::string avatar_drawable(Face face = Face::resting);

}  // namespace luban::os
