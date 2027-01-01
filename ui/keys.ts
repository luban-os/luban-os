// keys: what a phone's keyboard does not have, in two rows under the terminal. Pressing one leaves the keyboard's
// focus where it is; Ctrl and Alt stay pressed until the next key. The cap is the button itself, so what a press
// draws is the cap and no more.
import { column, given, row, run, select, text, toolButton, view } from "openmui";

const mods = given("mods", {});

const held = (name: string) => name === "ctrl" ? mods.ctrl : name === "alt" ? mods.alt : null;

const key = (label: string, name: string, id: string = name) => {
  const down = held(name);
  return toolButton(
    { id: `key.${id}`, label, width: 40, grow: 1, height: 40, padding: 0, radius: 8, justify: "center", focusable: false,
      background: "surface_variant", ...(down === null ? {} : { selected: down }), onActivated: run("os.key", { key: name }) },
    [text({ id: `key.${id}.words`, text: label, style: "label", color: down === null ? "text" : select(down, "accent", "text"), wrap: false })],
  );
};

export default view("keys", column({ id: "keys", width: "100%", gap: 5, padding: 6, background: "background", shrink: 0 }, [
  row({ id: "keys.first", width: "100%", gap: 5 }, [key("Esc", "Escape"), key("/", "/", "slash"), key("-", "-", "minus"), key("Home", "Home"), key("↑", "Up"), key("End", "End"), key("PgUp", "PageUp")]),
  row({ id: "keys.second", width: "100%", gap: 5 }, [key("Tab", "Tab"), key("Ctrl", "ctrl"), key("Alt", "alt"), key("←", "Left"), key("↓", "Down"), key("→", "Right"), key("PgDn", "PageDown")]),
]));
