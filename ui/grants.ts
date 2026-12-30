// grants: what was let for longer than once, each to be taken back.
import { button, column, each, given, model, row, run, scrollView, text, tr, view, when } from "openmui";

const luban = given("luban", {});

export default view("grants", scrollView({ id: "grants", width: "100%", height: "100%" }, [column({ id: "grants.all", width: "100%", gap: 6, padding: 12 }, [
  when(luban.grants.eq(0), text({ id: "grants.none", text: tr("os.no_grants"), style: "caption", color: "text_muted" })),
  each(model("grants"), (one) => row({ width: "100%", gap: 10, align: "center", padding: 10, radius: 10, background: "surface_variant" }, [
    column({ id: "grant.words", grow: 1, minWidth: 0, gap: 2 }, [
      text({ id: "grant.who", text: one.title, style: "label", wrap: false }),
      text({ id: "grant.about", text: one.about, style: "caption", color: "text_muted", wrap: false, maxLines: 1 }),
    ]),
    button({ id: "grant.back", text: tr("os.take_back"), variant: "ghost", onActivated: run("os.revoke", { word: one.word }) }),
  ])),
])]));
