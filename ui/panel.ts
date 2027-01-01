// panel: on a phone, what the title bar says, dropped from Mui: an agent asking first, then the terminals, then what
// is beside them. A choice made here closes it.
import { box, button, column, each, given, icon, model, row, run, select, separator, text, toolButton, tr, view, when } from "openmui";
import type { Row } from "openmui";

const banner = given("banner", {}), luban = given("luban", {}), width = given("panel_width", 320);

const terminal = (one: Row) => row({ width: "100%", height: 40, align: "center", gap: 4, radius: 10, background: select(one.active, "surface_variant", "transparent") }, [
  toolButton({ id: "tabs.show", label: one.title, height: 40, width: "auto", grow: 1, justify: "start", focusable: false, onActivated: run("os.tab.show", { id: one.id }) }, [
    row({ id: "tabs.face", gap: 9, align: "center", paddingX: 10 }, [
      box({ id: "tabs.dot", width: 8, height: 8, radius: 4, background: one.color }),
      text({ id: "tabs.title", text: one.title, style: "label", wrap: false, maxLines: 1 }),
      when(one.system.ne(""), text({ id: "tabs.system", text: one.system, style: "caption", color: "text_muted", wrap: false })),
    ]),
  ]),
  toolButton({ id: "tabs.close", label: tr("os.close"), width: 36, height: 36, focusable: false, onActivated: run("os.tab.close", { id: one.id }) }, [icon({ id: "tabs.close.icon", name: "close", size: 12, color: "text_muted" })]),
]);

const place = (id: string, glyph: string, title: string, to: string) => toolButton(
  { id: `to.${id}`, label: tr(title), height: 56, width: 40, grow: 1, focusable: false, onActivated: run("os.page", { to }) },
  [column({ id: `to.${id}.face`, width: "100%", align: "center", justify: "center", gap: 4 }, [
    icon({ id: `to.${id}.icon`, name: glyph, size: 18, color: "text_muted" }),
    text({ id: `to.${id}.words`, text: tr(title), style: "caption", color: "text_muted", wrap: false }),
  ])],
);

export default view("panel", column({ id: "panel", width, gap: 2, padding: 4 }, [
  when(banner.question.gt(0), column({ id: "ask", width: "100%", gap: 8, padding: 10, radius: 12, borderWidth: 1, borderColor: "warning", background: "surface" }, [
    row({ id: "ask.head", gap: 8, align: "center" }, [
      icon({ id: "ask.icon", name: "shield_ask", size: 16, color: "warning" }),
      text({ id: "ask.who", text: banner.title, style: "label", grow: 1, minWidth: 0 }),
    ]),
    text({ id: "ask.what", text: banner.what, style: "caption", color: "text_muted", maxLines: 2 }),
    row({ id: "ask.answers", gap: 8, width: "100%" }, [
      when(banner.whole, button({ id: "ask.once", text: tr("os.once"), variant: "primary", grow: 1, onActivated: run("os.answer", { question: banner.question, answer: "once" }) })),
      button({ id: "ask.deny", text: tr("os.deny"), variant: "secondary", grow: 1, onActivated: run("os.answer", { question: banner.question, answer: "deny" }) }),
      button({ id: "ask.more", text: tr("os.more"), variant: "ghost", onActivated: run("os.question", { question: banner.question }) }),
    ]),
  ])),
  each(model("tabs"), terminal),
  when(luban.home.ne(""), toolButton({ id: "new.shell", label: tr("os.new_terminal"), width: "100%", height: 40, justify: "start", focusable: false, onActivated: run("os.tab.new", { system: luban.home }) }, [
    row({ id: "new.shell.face", gap: 9, align: "center", paddingX: 10 }, [
      icon({ id: "new.shell.icon", name: "plus", size: 14, color: "text_muted" }),
      text({ id: "new.shell.words", text: tr("os.new_terminal"), style: "label" }),
    ]),
  ])),
  when(luban.machine, toolButton({ id: "new.here", label: tr("os.this_machine"), width: "100%", height: 40, justify: "start", focusable: false, onActivated: run("os.tab.new", { system: "" }) }, [
    row({ id: "new.here.face", gap: 9, align: "center", paddingX: 10 }, [
      icon({ id: "new.here.icon", name: "plus", size: 14, color: "text_muted" }),
      text({ id: "new.here.words", text: tr("os.this_machine"), style: "label" }),
    ]),
  ])),
  each(model("other_systems"), (system) => toolButton({ label: system.name, width: "100%", height: 40, justify: "start", focusable: false, onActivated: run("os.tab.new", { system: system.name }) }, [
    row({ id: "new.face", gap: 9, align: "center", paddingX: 10 }, [
      icon({ id: "new.icon", name: "box", size: 14, color: "text_muted" }),
      text({ id: "new.words", text: tr("os.open_in", { name: system.name }), style: "label" }),
    ]),
  ])),
  separator({ id: "panel.line", margin: 4 }),
  row({ id: "places", width: "100%", gap: 4 }, [
    when(luban.agents.gt(0), place("agents", "people", "os.agents", "agents")),
    place("systems", "box", "os.systems", "home"),
    place("settings", "settings", "os.settings", "settings"),
  ]),
]));
