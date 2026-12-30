// sheet: the second level, over the terminal. Its pages are views of their own; a page further in has the way back.
import { column, drawer, given, icon, row, run, slot, stack, text, toolButton, tr, view, when } from "openmui";

const sheet = given("sheet", ""), title = given("title", ""), width = given("sheet_width", 360);

export default view("sheet", drawer({ id: "sheet", open: sheet.ne(""), title, side: "start", size: width, onClosed: run("os.sheet", { to: "" }) }, [
  column({ id: "sheet.all", width: "100%", grow: 1, minHeight: 0, gap: 4 }, [
    when(sheet.ne("home"), row({ id: "sheet.backs", width: "100%", shrink: 0 }, [
      toolButton({ id: "sheet.back", label: tr("os.back"), height: 32, width: "auto", onActivated: run("os.back") }, [
        row({ id: "sheet.back.face", gap: 4, align: "center", paddingRight: 8 }, [
          icon({ id: "sheet.back.icon", name: "chevron_left", size: 18, color: "text_muted" }),
          text({ id: "sheet.back.words", text: tr("os.back"), style: "caption", color: "text_muted" }),
        ]),
      ]),
    ])),
    stack({ id: "sheet.page", grow: 1, minHeight: 0, width: "100%" }, [slot("page")]),
  ]),
]));
