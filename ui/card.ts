// card: what is beside the terminal, as a card in the middle of the window, as tall as what it says. A system, what was
// let and what this machine lacks take the whole window. One surface for both, so that going further does not close it;
// a page further in has the way back.
import { column, dialog, given, icon, row, run, scrollView, slot, text, toolButton, tr, view, when } from "openmui";

const carded = given("carded", false), page = given("page", ""), title = given("title", ""), inner = given("inner", false);
const size = given("card_size", { width: 420, height: "auto", content: 560 });

// (The dialog is the view itself: a box about it would lie over the terminal and take its presses.)
// Not modal: the title bar stays usable while it is open, and another of its items turns to its page.
export default view("card", dialog({ id: "card", modal: false, open: carded, title, width: size.width, maxWidth: size.width, height: size.height, onClosed: run("os.page", { to: "" }) }, [
  when(inner, row({ id: "card.backs", width: "100%", shrink: 0 }, [
    toolButton({ id: "card.back", label: tr("os.back"), height: 32, width: "auto", onActivated: run("os.back") }, [
      row({ id: "card.back.face", gap: 4, align: "center", paddingRight: 8 }, [
        icon({ id: "card.back.icon", name: "chevron_left", size: 18, color: "text_muted" }),
        text({ id: "card.back.words", text: tr("os.back"), style: "caption", color: "text_muted" }),
      ]),
    ]),
  ])),
  // What a page says is no wider than it is read at ease, also where the card takes the window.
  scrollView({ id: "card.scroll", width: "100%", maxHeight: size.content, grow: 1, minHeight: 0 }, [
    column({ id: "card.page", width: "100%", align: "center" }, [column({ id: "card.words", width: "100%", maxWidth: 640 }, [slot("page")])]),
  ]),
]));
