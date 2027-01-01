// machine: what this machine cannot do, and what is done instead.
import { column, each, given, model, text, tr, view, when } from "openmui";

const luban = given("luban", {});

export default view("machine", column({ id: "machine.all", width: "100%", gap: 8, padding: 12 }, [
  when(luban.missing.eq(0), text({ id: "machine.all.there", text: tr("os.all_there"), style: "caption", color: "text_muted" })),
  each(model("abilities"), (one) => column({ width: "100%", gap: 3, padding: 10, radius: 10, background: "surface_variant" }, [
    text({ id: "ability.what", text: one.what, style: "label" }),
    text({ id: "ability.otherwise", text: one.otherwise, style: "caption", color: "text_muted" }),
  ])),
]));
