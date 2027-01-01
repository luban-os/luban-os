// settings: what is seldom changed — what was let for longer, what this machine cannot do, how it looks, what it is.
import { column, given, icon, row, run, segmented, separator, slot, text, toggle, toolButton, tr, view, when, event } from "openmui";

const luban = given("luban", {}), look = given("look", "system");
const phone = given("phone", false), onDesktop = given("on_desktop", true), packageSource = given("package_source", ""), windowStyle = given("window_style", "unified");

const entry = (id: string, glyph: string, title: string, note: unknown) => toolButton(
  { id: `settings.${id}`, label: tr(title), width: "100%", height: "auto", justify: "start", onActivated: run("os.page", { to: id }) },
  [row({ id: `settings.${id}.face`, width: "100%", gap: 12, align: "center", paddingX: 10, paddingY: 12 }, [
    icon({ id: `settings.${id}.icon`, name: glyph, size: 18, color: "text_muted" }),
    text({ id: `settings.${id}.words`, text: tr(title), style: "label", grow: 1 }),
    text({ id: `settings.${id}.note`, text: note, style: "caption", color: "text_muted", wrap: false }),
    icon({ id: `settings.${id}.in`, name: "chevron_right", size: 16, color: "text_muted" }),
  ])],
);

export default view("settings", column({ id: "settings.all", width: "100%", gap: 4, padding: 4 }, [
  entry("grants", "shield_check", "os.permissions", tr("os.count", { count: luban.grants })),
  entry("machine", "box", "os.machine", tr("os.lacks", { count: luban.missing })),
  separator({ id: "settings.line", margin: 6 }),
  column({ id: "settings.look", gap: 8, paddingX: 10, paddingY: 6 }, [
    text({ id: "settings.look.title", text: tr("os.look"), style: "label" }),
    segmented({ id: "settings.look.choose", label: tr("os.look"), value: look, options: ["system", "light", "dark"],
      labels: [tr("os.look_system"), tr("os.look_light"), tr("os.look_dark")], onChanged: run("os.appearance", { look: event.value }) }),
  ]),
  when(phone.eq(false), column({ id: "settings.window", gap: 8, paddingX: 10, paddingY: 6 }, [
    text({ id: "settings.window.title", text: tr("os.window_style"), style: "label" }),
    segmented({ id: "settings.window.choose", label: tr("os.window_style"), value: windowStyle, options: ["unified", "system"],
      labels: [tr("os.window_unified"), tr("os.window_system")], onChanged: run("os.window_style", { style: event.value }) }),
  ])),
  when(phone, column({ id: "settings.source", gap: 8, paddingX: 10, paddingY: 6 }, [
    text({ id: "settings.source.title", text: tr("os.source"), style: "label" }),
    segmented({ id: "settings.source.choose", label: tr("os.source"), value: packageSource, options: ["CN", "GLOBAL"],
      labels: [tr("os.source_cn"), tr("os.source_global")], onChanged: run("os.package_source", { from: event.value }) }),
  ])),
  column({ id: "settings.mui", gap: 8, paddingX: 10, paddingY: 6 }, [
    text({ id: "settings.mui.title", text: tr("os.floating"), style: "label" }),
    slot("colours"),
    when(phone, toggle({ id: "settings.mui.desktop", label: tr("os.on_desktop"), checked: onDesktop, onChanged: run("os.desktop", { on: event.checked }) })),
  ]),
  separator({ id: "settings.line.about", margin: 6 }),
  column({ id: "settings.about", gap: 2, paddingX: 10 }, [
    text({ id: "settings.about.app", text: tr("os.about_app"), style: "caption", color: "text_muted" }),
    when(luban.there, text({ id: "settings.about.luban", text: tr("os.about_luban", { version: luban.version }), style: "caption", color: "text_muted" })),
  ]),
]));
