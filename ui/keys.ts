// keys: what a phone's keyboard does not have, in two rows under the terminal. Pressing one leaves the keyboard's
// focus where it is; Ctrl and Alt stay pressed until the next key.
import { column, given, row, run, select, text, toolButton, view } from "openmui";

const mods = given("mods", {});

const key = (label: string, name: string, id: string = name) => toolButton(
  { id: `key.${id}`, label, width: 40, grow: 1, height: 40, focusable: false, onActivated: run("os.key", { key: name }) },
  [column({ id: `key.${id}.cap`, width: "100%", height: "100%", align: "center", justify: "center", radius: 8,
    background: name === "ctrl" ? select(mods.ctrl, "accent_subtle", "surface_variant") : name === "alt" ? select(mods.alt, "accent_subtle", "surface_variant") : "surface_variant" },
    [text({ id: `key.${id}.words`, text: label, style: "label", color: name === "ctrl" ? select(mods.ctrl, "accent", "text") : name === "alt" ? select(mods.alt, "accent", "text") : "text", wrap: false })])],
);

export default view("keys", column({ id: "keys", width: "100%", gap: 5, padding: 6, background: "background", shrink: 0 }, [
  row({ id: "keys.first", width: "100%", gap: 5 }, [key("Esc", "Escape"), key("/", "/", "slash"), key("-", "-", "minus"), key("Home", "Home"), key("↑", "Up"), key("End", "End"), key("PgUp", "PageUp")]),
  row({ id: "keys.second", width: "100%", gap: 5 }, [key("Tab", "Tab"), key("Ctrl", "ctrl"), key("Alt", "alt"), key("←", "Left"), key("↓", "Down"), key("→", "Right"), key("PgDn", "PageDown")]),
]));
