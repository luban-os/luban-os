// What the views show, from what luban answers. Pure: an answer and the time go in, rows come out.
export module luban.os:model;

import std;
import omui.core;
import omui.view;

export namespace luban::os {

using omui::Row;
using omui::Value;

// "#rrggbb" of a system by its name: the same everywhere, for as long as it is called so.
std::string colour_of(std::string_view name);

// The systems of `luban --json ls`, each with how many runs of `luban --json ps` are in it.
std::vector<Row> system_rows(const Value& ls, const Value& ps, std::string_view chosen);
// The runs in one system; `now` in seconds since 1970.
std::vector<Row> run_rows(const Value& ps, std::string_view system, std::int64_t now);
// The versions of one system (`luban --json history NAME`), the one in effect marked, the latest first.
std::vector<Row> generation_rows(const Value& history, std::int64_t now);
// Who has a name (`luban --json agent`), with what each runs and whether a question of it waits.
std::vector<Row> agent_rows(const Value& agents, const Value& ps, const Value& may);
// What waits for the person's word, and what was let for longer (`luban --json may`).
std::vector<Row> question_rows(const Value& may, std::int64_t now);
std::vector<Row> grant_rows(const Value& may, std::int64_t now);
// The abilities this machine has not got (`luban --json setup --check`).
std::vector<Row> missing_rows(const Value& setup);

// The words of `luban` that answer one question: allow once, for two hours, always, or deny.
std::vector<std::string> answer_words(std::int64_t question, std::string_view answer);

// "just now", "3 minutes ago", in the person's language.
std::string ago(std::int64_t then, std::int64_t now);
// "3.2 MB".
std::string size_text(double bytes);

}  // namespace luban::os
