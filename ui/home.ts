// home: the sheet's first page — the systems, the agents, the settings.
import { box, button, column, each, given, icon, model, row, run, scrollView, separator, slot, text, toolButton, tr, view, when } from "openmui";
import type { Element, Row } from "openmui";

const luban = given("luban", {});

const system = (one: Row) => toolButton(
  { label: one.name, width: "100%", height: "auto", justify: "start", onActivated: run("os.system.choose", { name: one.name }) },
  [row({ id: "home.face", width: "100%", gap: 12, align: "center", paddingX: 10, paddingY: 10 }, [
    box({ id: "home.dot", width: 10, height: 10, radius: 5, background: one.color, shrink: 0 }),
    column({ id: "home.words", grow: 1, minWidth: 0, gap: 2 }, [
      text({ id: "home.name", text: one.name, style: "label", wrap: false }),
      text({ id: "home.edition", text: one.edition, style: "caption", color: "text_muted", wrap: false, maxLines: 1 }),
    ]),
    when(one.runs.gt(0), text({ id: "home.runs", text: tr("os.running_count", { count: one.runs }), style: "caption", color: "success", wrap: false })),
    icon({ id: "home.in", name: "chevron_right", size: 16, color: "text_muted" }),
  ])],
);

const entry = (id: string, glyph: string, title: string, count: Element | null) => toolButton(
  { id: `home.${id}`, label: tr(title), width: "100%", height: "auto", justify: "start", onActivated: run("os.sheet", { to: id }) },
  [row({ id: `home.${id}.face`, width: "100%", gap: 12, align: "center", paddingX: 10, paddingY: 12 }, [
    icon({ id: `home.${id}.icon`, name: glyph, size: 18, color: "text_muted" }),
    text({ id: `home.${id}.words`, text: tr(title), style: "label", grow: 1 }),
    ...(count ? [count] : []),
    icon({ id: `home.${id}.in`, name: "chevron_right", size: 16, color: "text_muted" }),
  ])],
);

export default view("home", scrollView({ id: "home", width: "100%", height: "100%" }, [column({ id: "home.all", width: "100%", gap: 2, padding: 4 }, [
  row({ id: "home.head", gap: 14, align: "center", paddingX: 10, paddingY: 8 }, [
    slot("avatar"),
    text({ id: "home.summary", text: tr("os.summary", { systems: luban.systems, runs: luban.agents }), style: "label", color: "text_muted", grow: 1, minWidth: 0 }),
  ]),
  row({ id: "home.systems", align: "center", paddingLeft: 10, height: 36 }, [
    text({ id: "home.systems.title", text: tr("os.systems"), style: "caption", color: "text_muted", grow: 1 }),
    button({ id: "home.new", text: tr("os.new_system"), icon: "plus", variant: "ghost", disabled: luban.there.eq(false), onActivated: run("os.system.new") }),
  ]),
  when(luban.there.eq(false), column({ id: "home.without", gap: 8, padding: 12, radius: 12, background: "surface_variant" }, [
    text({ id: "home.without.title", text: tr("os.no_luban"), style: "label" }),
    text({ id: "home.without.why", text: tr("os.no_luban_why"), style: "caption", color: "text_muted" }),
    text({ id: "home.without.command", text: "xlings install luban", style: "code" }),
  ])),
  when(luban.there.and(luban.systems.eq(0)), column({ id: "home.none", gap: 4, padding: 10 }, [
    text({ id: "home.none.title", text: tr("os.no_systems"), style: "label" }),
    text({ id: "home.none.why", text: tr("os.no_systems_why"), style: "caption", color: "text_muted" }),
  ])),
  each(model("systems"), system),
  separator({ id: "home.line", margin: 6 }),
  entry("agents", "people", "os.agents", when(luban.agents.gt(0), text({ id: "home.agents.count", text: luban.agents, style: "caption", color: "text_muted" }))),
  entry("settings", "settings", "os.settings", null),
])]));
