// question: one thing an agent waits to be let do, with every answer there is.
import { button, column, given, run, scrollView, text, tr, view } from "openmui";

const question = given("question", {});

const answer = (id: string, words: string, variant: string) => button({ id: `question.${id}`, text: tr(words), variant, width: "100%",
  onActivated: run("os.answer", { question: question.question, answer: id === "two_hours" ? "2h" : id }) });

export default view("question", scrollView({ id: "question", width: "100%", height: "100%" }, [column({ id: "question.all", width: "100%", gap: 10, padding: 12 }, [
  text({ id: "question.who", text: question.title, style: "heading" }),
  text({ id: "question.what", text: question.what, style: "body" }),
  text({ id: "question.where", text: question.where, style: "caption", color: "text_muted" }),
  answer("once", "os.once", "primary"),
  answer("two_hours", "os.two_hours", "secondary"),
  answer("always", "os.always", "secondary"),
  answer("deny", "os.deny", "ghost"),
])]));
