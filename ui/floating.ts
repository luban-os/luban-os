// floating: asked once on a phone, after the first system is there — whether Mui stays on the home screen.
import { button, column, run, text, tr, view } from "openmui";

export default view("floating", column({ id: "floating", width: "100%", gap: 12, padding: 4 }, [
  text({ id: "floating.why", text: tr("os.floating_why"), style: "body" }),
  button({ id: "floating.allow", text: tr("os.floating_allow"), variant: "primary", width: "100%", onActivated: run("os.desktop", { on: true }) }),
  button({ id: "floating.no", text: tr("os.floating_no"), variant: "ghost", width: "100%", onActivated: run("os.desktop", { on: false }) }),
]));
