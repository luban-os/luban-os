// shell: under the bar, the terminal and nothing else; below it, on a phone, the keys a phone lacks.
import { column, slot, view } from "openmui";

export default view("shell", column({ id: "shell", width: "100%", height: "100%", background: "background" }, [
  slot("screen"),
  slot("keys"),
]));
