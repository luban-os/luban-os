// bar: the window's title bar and the system's status bar in one (on a phone, the first row). Mui at the start, then the
// terminals that are open; at the end what the system says — an agent asking above all, then agents, systems and
// settings, each an icon and at most a few words. Its empty parts move the window.
import { box, column, each, given, icon, menu, menuItem, model, row, run, select, set, slot, text, toolButton, tr, view, when } from "openmui";

const banner = given("banner", {}), narrow = given("narrow", false), touch = given("touch", false), luban = given("luban", {});
const room = given("bar_room", { start: 0, end: 0 });
const reopens = given("reopens", false);
const adding = given("adding", false);

const side = select(touch, 40, 30);

const status = (id: string, label: string, glyph: string, words: unknown, to: string) => toolButton(
  { id: `status.${id}`, label: tr(label), height: 28, width: "auto", onActivated: run("os.page", { to }) },
  [row({ id: `status.${id}.face`, gap: 5, align: "center", paddingX: 7 }, [
    icon({ id: `status.${id}.icon`, name: glyph, size: 15, color: "text_muted" }),
    when(words !== null, text({ id: `status.${id}.words`, text: words ?? "", style: "caption", color: "text_muted", wrap: false })),
  ])],
);

// An answer in the bar: a pill of its height, the button itself.
const answer = (word: string, label: string, ground: string, ink: string) => toolButton(
  { id: `ask.${word}`, label: tr(label), width: "auto", height: 22, padding: 0, paddingX: 9, radius: 6, background: ground,
    onActivated: run("os.answer", { question: banner.question, answer: word }) },
  [text({ id: `ask.${word}.words`, text: tr(label), style: "caption", color: ink, wrap: false })],
);

export default view("bar", row({ id: "bar", themeScope: "bar", width: "100%", height: "100%", align: "center", gap: 4, paddingTop: 4, paddingLeft: room.start.add(6), paddingRight: room.end.add(6), background: "surface_variant", windowArea: "drag" }, [
  toolButton({ id: "top.avatar", label: tr("os.menu"), width: side, height: side, shrink: 0, onActivated: run("os.page", { to: "home" }) }, [slot("avatar")]),
  // The tabs stand on the bar's foot; the one shown is the content's own ground (its scope `tab`), joined to what is
  // below. A tab is one button, its ground the whole of it, its close button on it. They share the room as a browser's
  // do: all as wide as each other, narrower as they grow in number; in a crowd only the one shown has a close button.
  row({ id: "tabs", shrink: 1, minWidth: 0, height: "100%", align: "end", gap: 2, overflow: "clip" }, [
    // (An item of a list is named by its key, so its size is here and its id on the button within.)
    each(model("tabs"), (one) => row({ width: 176, shrink: 1, minWidth: select(one.active, 66, 28), height: 36 }, [toolButton(
      { id: "tabs.show", label: one.title, width: "100%", height: 36, padding: 0, radius: 10, radii: [10, 10, 0, 0],
        themeScope: select(one.active, "tab", "bar"), background: select(one.active, "background", "transparent"), onActivated: run("os.tab.show", { id: one.id }) },
      [row({ id: "tabs.face", width: "100%", height: "100%", gap: 7, align: "center", paddingLeft: 10, paddingRight: 5, overflow: "clip" }, [
        box({ id: "tabs.dot", width: 7, height: 7, radius: 4, shrink: 0, background: one.color }),
        text({ id: "tabs.title", text: one.title, style: "label", color: select(one.active, "text", "text_muted"), wrap: false, maxLines: 1, shrink: 1, minWidth: 0 }),
        when(one.roomy.and(one.system.ne("")), text({ id: "tabs.system", text: one.system, style: "caption", color: "text_muted", wrap: false, maxLines: 1, shrink: 1, minWidth: 0 })),
        box({ id: "tabs.rest", grow: 1, minWidth: 0 }),
        when(one.closable, toolButton({ id: "tabs.close", label: tr("os.close"), width: 20, height: 20, padding: 0, radius: 10, shrink: 0, themeScope: select(one.active, "tab_close", "bar_close"), onActivated: run("os.tab.close", { id: one.id }) }, [icon({ id: "tabs.close.icon", name: "close", size: 11, color: "text_muted" })])),
      ])],
    )])),
  ]),
  // A press opens a terminal; held (or with the other button) it drops the ways to open one, its + turned into a ×.
  row({ id: "new.place", height: "100%", align: "center", shrink: 0 }, [
    toolButton({ id: "top.new", label: tr("os.new_terminal"), width: side, height: side, onActivated: run("os.tab.default"), onHold: set(adding, true), onContext: set(adding, true) }, [slot("plus")]),
    menu({ id: "new", open: adding, onClosed: set(adding, false) }, [
      menuItem({ id: "new.shell", text: tr("os.new_terminal"), disabled: luban.home.eq(""), onActivated: run("os.tab.new", { system: luban.home }) }),
      when(luban.machine, menuItem({ id: "new.here", text: tr("os.this_machine"), onActivated: run("os.tab.new", { system: "" }) })),
      each(model("other_systems"), (system) => menuItem({ text: tr("os.open_in", { name: system.name }), onActivated: run("os.tab.new", { system: system.name }) })),
      menuItem({ id: "new.system", text: tr("os.new_system"), onActivated: run("os.system.new") }),
      when(reopens, menuItem({ id: "new.reopen", text: tr("os.reopen_tab"), onActivated: run("os.tab.reopen") })),
    ]),
  ]),
  box({ id: "bar.room", grow: 1, minWidth: 8 }),
  when(banner.question.gt(0).and(narrow.eq(false)), row({ id: "ask", height: 30, gap: 6, align: "center", paddingLeft: 9, paddingRight: 2, radius: 8, background: "surface", borderWidth: 1, borderColor: "warning", shrink: select(banner.whole, 0, 1), minWidth: 0 }, [
    icon({ id: "ask.icon", name: "shield_ask", size: 15, color: "warning" }),
    text({ id: "ask.who", text: banner.title, style: "label", wrap: false }),
    text({ id: "ask.what", text: banner.what, style: "caption", color: "text_muted", wrap: false, maxLines: 1, maxWidth: 300, shrink: select(banner.whole, 0, 1), minWidth: 0 }),
    when(banner.whole, answer("once", "os.once", "accent", "on_accent")),    // (only for a request read whole)
    answer("deny", "os.deny", "surface_variant", "text"),
    toolButton({ id: "ask.more", label: tr("os.more"), width: 26, height: 26, onActivated: run("os.question", { question: banner.question }) }, [icon({ id: "ask.more.icon", name: "chevron_down", size: 14, color: "text_muted" })]),
  ])),
  when(banner.question.gt(0).and(narrow), toolButton({ id: "ask.open", label: banner.title, width: "auto", height: 28, padding: 0, paddingX: 8, radius: 8,
    background: "surface", borderWidth: 1, borderColor: "warning", onActivated: run("os.question", { question: banner.question }) }, [
    row({ id: "ask.open.face", gap: 5, align: "center" }, [
      icon({ id: "ask.open.icon", name: "shield_ask", size: 15, color: "warning" }),
      text({ id: "ask.open.words", text: tr("os.asked"), style: "label", wrap: false }),
    ]),
  ])),
  when(narrow.eq(false), row({ id: "statuses", gap: 2, align: "center", shrink: 0 }, [
    when(luban.agents.gt(0), status("agents", "os.agents", "people", luban.agents, "agents")),
    when(luban.systems.gt(0), status("systems", "os.systems", "box", luban.systems, "home")),
    status("settings", "os.settings", "settings", null, "settings"),
  ])),
]));
