// agents: the agents that have a name here, and what runs for them.
import { button, column, each, given, icon, model, row, run, scrollView, select, text, tr, view, when } from "openmui";

const luban = given("luban", {});

export default view("agents", scrollView({ id: "agents", width: "100%", height: "100%" }, [column({ id: "agents.all", width: "100%", gap: 6, padding: 12 }, [
  when(luban.agents.eq(0), text({ id: "agents.none", text: tr("os.no_agents"), style: "caption", color: "text_muted" })),
  each(model("agents"), (one) => row({ width: "100%", gap: 12, align: "center", padding: 10, radius: 10, background: "surface_variant" }, [
    icon({ id: "agent.icon", name: "person", size: 18, color: "text_muted" }),
    column({ id: "agent.words", grow: 1, minWidth: 0, gap: 2 }, [
      text({ id: "agent.name", text: one.name, style: "label", wrap: false }),
      when(one.purpose.ne(""), text({ id: "agent.purpose", text: one.purpose, style: "caption", color: "text_muted", maxLines: 2 })),
      text({ id: "agent.state", text: one.state, style: "caption", color: select(one.waits, "warning", "text_muted"), wrap: false }),
    ]),
    when(one.run.gt(0), button({ id: "agent.stop", text: tr("os.stop"), variant: "ghost", onActivated: run("os.run.stop", { run: one.run }) })),
  ])),
])]));
