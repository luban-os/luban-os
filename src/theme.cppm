// The application's look: the brand's paper, ink and indigo over omui's theme. The ground of the interface is the
// terminal's, so the top bar and the terminal are one surface.
export module luban.os:theme;

import std;
import omui.core;
import omui.view;

export namespace luban::os {

[[nodiscard]] omui::Theme brand_theme(bool dark);

}  // namespace luban::os
