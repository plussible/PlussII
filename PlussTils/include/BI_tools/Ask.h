#pragma once

// Reads a question about a table ("total revenue by country", "top 5 products by profit", "average order value by month as a line")
// into the plot that answers it. It only knows the column names, so a question must name its columns; it never guesses one.

#include <BI_tools/EditorPolicy.h>
#include <pluss/error.h>
#include <algorithm>
#include <cctype>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace pluss::bi::editor::ask {

enum class Kind { Text, Number, Date };
struct Column { std::string name; Kind kind; };

struct Plan {
  std::string plot, group, measure, statistic, order, title;
  std::size_t limit = 0;   // 0: every category
};

namespace detail {
// Lower-case words separated by single spaces: "OrderNumber", "order_number" and "Order number" all read "order number".
inline std::string words(std::string_view text) {
  std::string out;
  bool gap = true;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (!std::isalnum(c)) { gap = true; continue; }
    const bool hump = i && std::islower(static_cast<unsigned char>(text[i - 1])) && std::isupper(c);
    if ((gap || hump) && !out.empty()) out += ' ';
    out += static_cast<char>(std::tolower(c));
    gap = false;
  }
  return out;
}
inline std::string padded(std::string_view text) { return " " + std::string(text) + " "; }
struct Mention { std::size_t at; std::size_t length; std::size_t column; };
inline std::optional<std::size_t> find_word(const std::string& haystack, const std::string& word) {
  // Whole words only, and a trailing "s" on the question's word still names the column ("products" names Product).
  for (const auto& form : {word, word + "s", word + "es"}) {
    if (const auto at = haystack.find(padded(form)); at != std::string::npos) return at;
  }
  return std::nullopt;
}
inline bool has(const std::string& question, std::initializer_list<const char*> phrases) {
  return std::any_of(phrases.begin(), phrases.end(), [&](const char* phrase) { return question.find(padded(phrase)) != std::string::npos; });
}
inline std::optional<std::size_t> number_after(const std::string& question, std::initializer_list<const char*> keys) {
  for (const char* key : keys) {
    const auto at = question.find(padded(key));
    if (at == std::string::npos) continue;
    std::istringstream rest(question.substr(at + std::string(key).size() + 1));
    std::size_t count = 0;
    if (rest >> count && count > 0) return count;
  }
  return std::nullopt;
}
inline std::string title_case(std::string text) {
  if (!text.empty()) text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
  return text;
}
}  // namespace detail

inline Plan parse(std::string_view asked, const std::vector<Column>& columns) {
  using namespace detail;
  const auto question = padded(words(asked));
  if (question.size() <= 2) throw pluss::Error("Type a question that names a column, for example: total " +
                                             (columns.empty() ? std::string("sales") : columns.front().name) + " by region");

  // The columns the question names, longest name first so "order date" is not read as "order", each at its place in the question.
  std::vector<Mention> named;
  std::string left = question;
  std::vector<std::size_t> order(columns.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  const auto spoken = [&](std::size_t i) {
    const auto& name = columns[i].name;
    return words(name.substr(name.find('.') == std::string::npos ? 0 : name.find('.') + 1));
  };
  std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) { return spoken(a).size() > spoken(b).size(); });
  for (const auto i : order) {
    const auto word = spoken(i);
    if (word.empty()) continue;
    if (const auto at = find_word(left, word)) {
      named.push_back({*at, word.size(), i});
      for (std::size_t k = *at + 1; k < *at + 1 + word.size() && k < left.size(); ++k) left[k] = '#';   // a word names one column
    }
  }
  std::sort(named.begin(), named.end(), [](const auto& a, const auto& b) { return a.at < b.at; });
  if (named.empty()) {
    std::string examples;
    for (std::size_t i = 0; i < columns.size() && i < 6; ++i) examples += (i ? ", " : "") + columns[i].name;
    throw pluss::Error("The question names no column of this table. Columns you can ask about: " + examples);
  }

  Plan plan;
  // The word before "by" / "per" names the number; the column after it names the groups.
  std::optional<std::size_t> group_column, number_column;
  std::size_t by_at = std::string::npos;
  for (const char* key : {" by ", " per ", " for each ", " in each ", " across ", " of each ", " each "}) {
    const auto at = question.find(key);
    if (at != std::string::npos && at < by_at) by_at = at + std::string(key).size() - 1;
  }
  // Columns before and after the "by": the number is usually named first and the groups after. A numeric column can also be the
  // groups (a year), and "top 5 region by amount" names the number last, so each reading is tried in turn.
  std::vector<std::size_t> before, after;
  for (const auto& mention : named) (by_at != std::string::npos && mention.at >= by_at ? after : before).push_back(mention.column);
  const auto pick = [&](const std::vector<std::size_t>& list, bool numeric) -> std::optional<std::size_t> {
    for (const auto i : list) if ((columns[i].kind == Kind::Number) == numeric) return i;
    return std::nullopt;
  };
  group_column = pick(after, false);
  number_column = pick(before, true);
  if (!group_column) {
    if (const auto later = pick(after, true)) {
      if (const auto text = pick(before, false)) { group_column = text; if (!number_column) number_column = later; }
      else group_column = later;
    } else group_column = pick(before, false);
  }
  if (group_column && number_column == group_column) number_column = std::nullopt;

  // The statistic.
  if (has(question, {"how many", "count", "number of"})) plan.statistic = "count";
  else if (has(question, {"distinct", "unique", "different"})) plan.statistic = "distinct";
  else if (has(question, {"average", "avg", "mean"})) plan.statistic = "mean";
  else if (has(question, {"median"})) plan.statistic = "median";
  else if (has(question, {"maximum", "max"})) plan.statistic = "max";
  else if (has(question, {"minimum", "min"})) plan.statistic = "min";
  else plan.statistic = "sum";

  if (!group_column) throw pluss::Error("Say what to split by, for example: " + (number_column ? columns[*number_column].name : std::string("total")) +
                                        " by " + [&] { for (const auto& c : columns) if (c.kind == Kind::Text) return c.name; return std::string("category"); }());
  plan.group = columns[*group_column].name;
  if (number_column) plan.measure = columns[*number_column].name;
  else if (plan.statistic == "count" || plan.statistic == "distinct") plan.measure = plan.group;   // rows are counted, whatever the column
  else throw pluss::Error("Name the number to " + std::string(plan.statistic == "sum" ? "add up" : "work out") + ", for example: " + plan.statistic + " " +
                          [&] { for (const auto& c : columns) if (c.kind == Kind::Number) return c.name; return std::string("amount"); }() + " by " + plan.group);

  // The order and how many categories: "top 5", "bottom 3", "best", "lowest".
  const bool smallest = has(question, {"bottom", "worst", "lowest", "least", "fewest", "smallest"});
  const bool largest = has(question, {"top", "best", "highest", "most", "largest", "biggest"});
  if (smallest || largest) plan.order = smallest ? "smallest" : "largest";
  if (const auto count = number_after(question, {"top", "bottom", "best", "worst", "first"})) {
    plan.limit = *count;
    if (plan.order.empty()) plan.order = "largest";
  }

  // The plot: a trend over a date or period is a line; shares are a pie; otherwise bars.
  const auto kind = columns[*group_column].kind;
  if (has(question, {"pie", "share", "proportion", "split", "percentage"})) plan.plot = "pie";
  else if (has(question, {"map"})) plan.plot = "map";
  else if (has(question, {"area"})) plan.plot = "area";
  else if (has(question, {"line", "trend", "over time", "timeline"}) || kind == Kind::Date) plan.plot = "line";
  else if (has(question, {"bar", "bars", "horizontal"})) plan.plot = "horizontal";
  else plan.plot = EditorPolicy::default_plot_kind;
  if (plan.plot == "line" || plan.plot == "area") plan.order = {};   // a trend keeps its order

  const std::string what = plan.statistic == "count" ? "Count of " + plan.group
                           : plan.statistic == "distinct" ? "Distinct " + plan.measure
                           : title_case(plan.statistic == "mean" ? std::string("average") : plan.statistic) + " of " + plan.measure;
  plan.title = (plan.limit ? (plan.order == "smallest" ? "Bottom " : "Top ") + std::to_string(plan.limit) + ": " : std::string()) + what + " by " + plan.group;
  return plan;
}

}  // namespace pluss::bi::editor::ask
