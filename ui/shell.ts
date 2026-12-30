// shell: the one main screen. Over the terminal, the avatar, the terminals that are open and a new one; under them what an
// agent asks; below the terminal, on a phone, the keys a phone lacks.
import { box, button, column, each, given, icon, menu, menuItem, model, row, run, scrollView, select, set, signal, slot, text, toolButton, tr, view, when } from "openmui";

const banner = given("banner", {}), touch = given("touch", false), narrow = given("narrow", false);
const adding = signal(false, "adding");

const side = select(touch, 40, 32);

export default view("shell", column({ id: "shell", width: "100%", height: "100%", background: "background" }, [
  row({ id: "top", width: "100%", height: select(touch, 52, 46), align: "center", gap: 6, paddingX: 8, shrink: 0 }, [
    toolButton({ id: "top.avatar", label: tr("os.menu"), width: 40, height: 40, onActivated: run("os.sheet", { to: "home" }) }, [slot("avatar")]),
    scrollView({ id: "tabs", grow: 1, minWidth: 0, height: 36, horizontal: true, vertical: false }, [
      row({ id: "tabs.row", gap: 4, height: 36, align: "center" }, [
        each(model("tabs"), (one) => row({ height: 32, align: "center", gap: 2, paddingRight: 4, radius: 10, background: select(one.active, "surface_variant", "transparent") }, [
          toolButton({ id: "tabs.show", label: one.title, height: 32, width: "auto", onActivated: run("os.tab.show", { id: one.id }) }, [
            row({ id: "tabs.face", gap: 7, align: "center", paddingX: 10 }, [
              box({ id: "tabs.dot", width: 7, height: 7, radius: 4, background: one.color }),
              text({ id: "tabs.title", text: one.title, style: "label", color: select(one.active, "text", "text_muted"), wrap: false, maxLines: 1, maxWidth: 140 }),
              when(one.system.ne(""), text({ id: "tabs.system", text: one.system, style: "caption", color: "text_muted", wrap: false })),
            ]),
          ]),
          when(one.active, toolButton({ id: "tabs.close", label: tr("os.close"), width: 24, height: 24, onActivated: run("os.tab.close", { id: one.id }) }, [icon({ id: "tabs.close.icon", name: "close", size: 12, color: "text_muted" })])),
        ])),
      ]),
    ]),
    toolButton({ id: "top.new", label: tr("os.new_terminal"), width: side, height: side, onActivated: set(adding, true) }, [icon({ id: "top.new.icon", name: "plus", size: 18, color: "text_muted" })]),
    menu({ id: "new", open: adding, onClosed: set(adding, false) }, [
      menuItem({ id: "new.here", text: tr("os.here"), onActivated: run("os.tab.new", { system: "" }) }),
      each(model("systems"), (system) => menuItem({ text: tr("os.open_in", { name: system.name }), onActivated: run("os.tab.new", { system: system.name }) })),
      menuItem({ id: "new.system", text: tr("os.new_system"), onActivated: run("os.system.new") }),
    ]),
  ]),
  box({ id: "top.line", width: "100%", height: 1, background: "border", shrink: 0 }),
  when(banner.question.gt(0), row({ id: "banner", width: "100%", direction: select(narrow, "column", "row"), gap: 8, paddingX: 14, paddingY: 10, background: "surface_variant", shrink: 0 }, [
    row({ id: "banner.head", gap: 10, grow: 1, minWidth: 0 }, [
      icon({ id: "banner.icon", name: "shield_ask", size: 18, color: "warning" }),
      column({ id: "banner.words", grow: 1, minWidth: 0, gap: 2 }, [
        text({ id: "banner.who", text: banner.title, style: "label" }),
        text({ id: "banner.what", text: banner.what, style: "caption", color: "text_muted", maxLines: 2 }),
      ]),
    ]),
    row({ id: "banner.answers", gap: 8, justify: "end", align: "center", shrink: 0 }, [
      button({ id: "banner.more", text: tr("os.more"), variant: "ghost", onActivated: run("os.question", { question: banner.question }) }),
      button({ id: "banner.deny", text: tr("os.deny"), variant: "secondary", onActivated: run("os.answer", { question: banner.question, answer: "deny" }) }),
      button({ id: "banner.once", text: tr("os.once"), variant: "primary", onActivated: run("os.answer", { question: banner.question, answer: "once" }) }),
    ]),
  ])),
  slot("screen"),
  slot("keys"),
]));
