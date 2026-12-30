// float: what a hold on the floating Mui opens — how she is coloured, whether she stays over the home screen.
import { button, column, event, given, row, run, slot, text, toggle, tr, view, when } from "openmui";

const phone = given("phone", false), onDesktop = given("on_desktop", true);

// The card is as wide as its row of colourings.
export default view("float", column({ id: "float", width: 288, gap: 10, padding: 12 }, [
  text({ id: "float.title", text: tr("os.floating"), style: "label" }),
  slot("colours"),
  when(phone, toggle({ id: "float.desktop", label: tr("os.on_desktop"), checked: onDesktop, onChanged: run("os.desktop", { on: event.checked }) })),
  button({ id: "float.more", text: tr("os.settings"), variant: "ghost", icon: "settings", width: "100%", onActivated: run("os.page", { to: "settings" }) }),
]));
