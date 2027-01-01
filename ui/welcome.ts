// welcome: the first page, where there is no system yet (and the sheet's page for another one): which edition of Luban
// to make. The one choice; what luban does and asks after it is read in the terminal it opens.
import { button, column, given, icon, row, run, text, toolButton, tr, view, when } from "openmui";

const luban = given("luban", {});

const edition = (name: string, what: string, recommended: boolean = false) => toolButton(
  { id: `edition.${name}`, label: name, width: "100%", height: "auto", padding: 0, radius: 12, background: "surface", borderWidth: 1,
    borderColor: recommended ? "accent" : "border", justify: "start", onActivated: run("os.system.create", { edition: name }) },
  [row({ id: `edition.${name}.face`, width: "100%", gap: 10, align: "center", paddingX: 14, paddingY: 12 }, [
    column({ id: `edition.${name}.words`, grow: 1, minWidth: 0, gap: 3 }, [
      row({ id: `edition.${name}.head`, gap: 8, align: "center" }, [
        text({ id: `edition.${name}.name`, text: name, style: "label" }),
        when(recommended, text({ id: `edition.${name}.recommended`, text: tr("os.recommended"), style: "caption", color: "accent" })),
      ]),
      text({ id: `edition.${name}.what`, text: tr(what), style: "caption", color: "text_muted" }),
    ]),
    icon({ id: `edition.${name}.in`, name: "chevron_right", size: 16, color: "text_muted" }),
  ])],
);

// A choice is offered where there is a luban to make it; where there is none, what brings it and this machine's terminal.
const carried = luban.carried.ne(false);

export default view("welcome", column({ id: "welcome.all", width: "100%", align: "center", gap: 8, padding: 12 }, [
    column({ id: "welcome.list", width: "100%", maxWidth: 460, gap: 8 }, [
      when(carried, column({ id: "welcome.choice", gap: 8 }, [
        text({ id: "welcome.title", text: tr("os.welcome"), style: "title" }),
        text({ id: "welcome.why", text: tr("os.welcome_why"), style: "caption", color: "text_muted" }),
        when(luban.refused.ne(""), text({ id: "welcome.refused", text: luban.refused, style: "caption", color: "warning" })),
        edition("core", "os.edition_core", true),
        edition("tiny", "os.edition_tiny"),
        edition("tiny-musl", "os.edition_tiny_musl"),
        edition("agent-workspace", "os.edition_agent"),
      ])),
      when(luban.carried.eq(false), column({ id: "welcome.without", gap: 6, padding: 12, radius: 12, background: "surface_variant" }, [
        text({ id: "welcome.without.title", text: tr("os.no_luban"), style: "label" }),
        text({ id: "welcome.without.command", text: "xlings install luban", style: "code" }),
      ])),
      when(luban.machine, button({ id: "welcome.machine", text: tr("os.this_machine"), variant: "ghost", onActivated: run("os.tab.new", { system: "" }) })),
    ]),
]));
