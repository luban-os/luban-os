// system: one Linux system — open a terminal in it, what runs in it, the versions it was; removing it at the foot.
import { button, column, each, given, icon, model, row, run, scrollView, select, separator, text, tr, view, when } from "openmui";

const chosen = given("chosen", {});

const section = (id: string, title: string) => text({ id, text: tr(title), style: "caption", color: "text_muted", paddingTop: 10 });

export default view("system", scrollView({ id: "system", width: "100%", height: "100%" }, [column({ id: "system.all", width: "100%", gap: 8, padding: 12 }, [
  text({ id: "system.edition", text: chosen.about, style: "caption", color: "text_muted" }),
  button({ id: "system.enter", text: tr("os.enter"), variant: "primary", width: "100%", onActivated: run("os.tab.new", { system: chosen.name }) }),
  section("system.running", "os.running"),
  when(chosen.runs.eq(0), text({ id: "system.idle", text: tr("os.nothing_runs"), style: "caption", color: "text_muted" })),
  each(model("runs"), (one) => row({ width: "100%", gap: 10, align: "center", padding: 10, radius: 10, background: "surface_variant" }, [
    column({ id: "run.words", grow: 1, minWidth: 0, gap: 2 }, [
      text({ id: "run.command", text: one.command, style: "code", wrap: false, maxLines: 1 }),
      text({ id: "run.about", text: one.about, style: "caption", color: "text_muted", wrap: false, maxLines: 1 }),
    ]),
    button({ id: "run.stop", text: tr("os.stop"), variant: "ghost", onActivated: run("os.run.stop", { run: one.run }) }),
  ])),
  section("system.versions", "os.versions"),
  each(model("generations"), (one) => row({ width: "100%", gap: 10, align: "center", paddingY: 6 }, [
    icon({ id: "generation.icon", name: "history", size: 16, color: select(one.current, "accent", "text_muted") }),
    column({ id: "generation.words", grow: 1, minWidth: 0 }, [
      text({ id: "generation.title", text: one.title, style: "body", wrap: false, maxLines: 1 }),
      text({ id: "generation.about", text: one.about, style: "caption", color: "text_muted", wrap: false, maxLines: 1 }),
    ]),
  ])),
  when(chosen.versions.gt(1), button({ id: "system.rollback", text: tr("os.go_back"), icon: "undo", variant: "secondary", width: "100%", onActivated: run("os.system.back", { name: chosen.name }) })),
  separator({ id: "system.line", margin: 8 }),
  text({ id: "system.remove.why", text: tr("os.remove_why"), style: "caption", color: "text_muted" }),
  button({ id: "system.remove", text: tr("os.remove"), variant: "danger", width: "100%", onActivated: run("os.system.remove", { name: chosen.name }) }),
])]));
