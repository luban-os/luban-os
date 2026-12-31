// The application's look: the brand's paper, ink and indigo over omui's theme. The title bar is a deep strip against the
// terminal's ground, and the tab shown is a piece of that ground reaching up into it.
export module luban.os:theme;

import std;
import omui.core;
import omui.view;

export namespace luban::os {

[[nodiscard]] omui::Theme brand_theme(bool dark);
// The title bar's own colours (the scope `bar`): deep ink under a light appearance, deep indigo under a dark one, with
// what is on it light. The shown tab is in the scope `tab`, which is the content's.
[[nodiscard]] omui::Theme bar_theme(bool dark);
// The tab that is shown does not light under the pointer; a close button does, on it and on another tab alike.
[[nodiscard]] omui::Theme shown_tab_theme(bool dark);
[[nodiscard]] omui::Theme shown_close_theme(bool dark);
[[nodiscard]] omui::Theme bar_close_theme(bool dark);

}  // namespace luban::os
