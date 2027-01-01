#pragma once

#include <BI_tools/EditorPolicy.h>
#include <BI_tools/Models.h>
#include <BI_tools/Forecast.h>
#include <table/DataFrame.h>
#include <pluss/codeh/timeline_factory.h>
#include <optional>
#include <sstream>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>

namespace pluss::bi::editor::operations {

using Frame = pluss::table::DataFrame;
using Args = std::vector<std::string>;

// One statistic of a column for each combination of the key columns: the group summary, for any number of keys.
// The statistic is one of sum, mean, median, min, max, count and distinct.
inline Frame summarize_by(const Frame& frame, const std::vector<std::string>& keys, const std::string& measure,
                          std::string_view statistic) {
  std::vector<std::string_view> names(keys.begin(), keys.end());
  const auto grouped = frame.group().by(pluss::msharp::RangeView::Of<std::string_view>(names));
  if (statistic == "count") return grouped.count(measure);
  if (statistic == "distinct") return grouped.ndistinct(measure);
  if (statistic == "sum") return grouped.sum(measure);
  if (statistic == "mean") return grouped.mean(measure);
  if (statistic == "median") return grouped.median(measure);
  if (statistic == "min") return grouped.min(measure);
  return grouped.max(measure);
}

enum class Input { Column, Numeric, Text, Name, Positive, Choice, Number, Literal, TimeColumn, Columns, Aggregates };
inline constexpr std::array input_names{"column", "numeric", "text", "name", "positive", "choice", "number", "literal", "timecolumn", "columns", "aggregates"};
struct Field {
  Input type;
  std::string_view label;
  Args choices{};
  bool distinct = false;
  std::string_view role{};
  std::optional<std::size_t> value_from{};
  // An optional field follows every required one. It carries its default, so a step saved before the field existed
  // still replays, and the form shows it under Options.
  std::string_view initial{};
  bool optional = false;
};
inline Field option(Input type, std::string_view label, std::string_view initial, Args choices = {}) {
  return Field{type, label, std::move(choices), false, {}, {}, initial, true};
}
struct Category {
  std::string_view id, label;
};

struct Operation {
  std::string_view id;
  Category category;
  std::string_view label, output;
  std::vector<Field> fields;
  Frame (*run)(const Frame&, const Args&);
};

inline double numeric(std::string_view text) {
  try {
    std::size_t used = 0;
    const double value = std::stod(std::string(text), &used);
    if (used == text.size()) return value;
  } catch (const std::exception&) {}
  throw pluss::Error("Enter a valid number");
}

inline pluss::Timeline calendar_date(std::string_view value) {
  try {
    const auto date = pluss::timeline::make(value);
    if (pluss::timeline::format(date, "%Y-%m-%d").at(0) == value) return date;
  } catch (const std::exception&) {}
  throw pluss::Error("Enter a valid calendar date");
}

inline constexpr std::int64_t minimum_count = 1;

inline std::int64_t positive(const std::string& text) {
  std::int64_t n{};
  const auto end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, n);
  if (result.ec != std::errc{} || result.ptr != end || n < minimum_count)
    throw pluss::Error("Enter a positive whole number");
  return n;
}

inline double scalar(const pluss::table::ShelfValue& value) { return value.as_series().items<double>().at(0); }

// A list of column names as the form sends it: joined by the list separator, each one a real column, none repeated.
inline std::vector<std::string> column_list(std::string_view joined, const std::vector<std::string>& existing) {
  std::vector<std::string> names;
  std::size_t start = 0;
  for (;;) {
    const auto at = joined.find(EditorPolicy::list_separator, start);
    names.emplace_back(joined.substr(start, at == joined.npos ? at : at - start));
    if (at == joined.npos) break;
    start = at + 1;
  }
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (std::find(existing.begin(), existing.end(), names[i]) == existing.end())
      throw pluss::Error("Unknown column: " + names[i]);
    if (std::find(names.begin(), names.begin() + static_cast<std::ptrdiff_t>(i), names[i]) != names.begin() + static_cast<std::ptrdiff_t>(i))
      throw pluss::Error("Choose each column once");
  }
  return names;
}

// A list of calculations as the form sends it: each is a real column and one of the group statistics, joined by the pair
// separator; the entries are joined by the list separator. A column may appear with several statistics, never twice with
// the same one.
inline std::vector<std::pair<std::string, std::string>> aggregate_list(std::string_view joined, const std::vector<std::string>& existing) {
  std::vector<std::pair<std::string, std::string>> entries;
  std::size_t start = 0;
  for (;;) {
    const auto at = joined.find(EditorPolicy::list_separator, start);
    const auto entry = joined.substr(start, at == joined.npos ? at : at - start);
    const auto cut = entry.find(EditorPolicy::pair_separator);
    if (cut == entry.npos) throw pluss::Error("Choose a statistic for each calculation");
    entries.emplace_back(std::string(entry.substr(0, cut)), std::string(entry.substr(cut + 1)));
    if (at == joined.npos) break;
    start = at + 1;
  }
  for (std::size_t i = 0; i < entries.size(); ++i) {
    if (std::find(existing.begin(), existing.end(), entries[i].first) == existing.end())
      throw pluss::Error("Unknown column: " + entries[i].first);
    if (std::find(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(i), entries[i]) != entries.begin() + static_cast<std::ptrdiff_t>(i))
      throw pluss::Error("Choose each calculation once");
  }
  return entries;
}

// Statistic tables carry their row names as labels; the grid shows columns, so make them the first column.
inline Frame labelled(Frame table, const std::string& name) {
  Args names{name};
  for (const auto& feature : table.features()) names.push_back(feature);
  return table.labels().reset(name).features(names);
}

// Numeric columns only: statistics over text or dates would fail or mean nothing.
inline Frame numeric_columns(const Frame& f) {
  Args names;
  for (const auto& name : f.features())
    if (f.features(name).kind() == pluss::table::ShelfKind::Series) names.push_back(name);
  if (names.empty()) throw pluss::Error("This table has no numeric columns");
  return f.features(names);
}

// The model a regression form describes: response, predictors and kind come first, the options after them.
inline models::Spec model_spec(const Frame& f, const Args& a, std::size_t options) {
  models::Spec spec;
  spec.response = a[0];
  spec.predictors = column_list(a[1], f.features());
  spec.kind = a[2];
  spec.degree = positive(a[options]);
  spec.tau = numeric(a[options + 1]);
  spec.level = numeric(a[options + 2]);
  spec.errors = a[options + 3];
  return spec;
}

// The model a classification form describes: the response of two or more classes, the predictors, then the threshold after the options.
inline models::Spec classification_spec(const Frame& f, const Args& a) {
  models::Spec spec;
  spec.response = a[0];
  spec.predictors = column_list(a[1], f.features());
  spec.kind = "Logistic";
  return spec;
}

// Numbers typed with commas, as in "0.05, 0.5, 0.95".
inline std::vector<double> number_list(std::string_view joined) {
  std::vector<double> points;
  std::size_t start = 0;
  for (;;) {
    const auto at = joined.find(',', start);
    auto piece = joined.substr(start, at == joined.npos ? at : at - start);
    while (!piece.empty() && piece.front() == ' ') piece.remove_prefix(1);
    while (!piece.empty() && piece.back() == ' ') piece.remove_suffix(1);
    points.push_back(numeric(piece));
    if (at == joined.npos) break;
    start = at + 1;
  }
  return points;
}

template<pluss::table::RankTieRule Ties, bool Percentage = false>
inline Frame rank(const Frame& f, const Args& a) {
  using Nulls = pluss::table::RankNullRule;
  const auto nulls = a[3] == "First" ? Nulls::Top : a[3] == "Last" ? Nulls::Bottom : Nulls::Keep;
  return f.assign(a[1], f.features(a[0]).rank(Ties, nulls, a[2] == "Lowest first", Percentage));
}

inline Frame pivot(const Frame& frame, const Args& args) {
  const auto distinct = [&](const std::string& key) {
    return frame.features(Args{key}).drop_duplicates().ncases();
  };
  const auto width = distinct(args[1]);
  if (!EditorPolicy::pivot_fits(distinct(args[0]), width))
    throw pluss::Error("Too many pivot groups. Filter the table or choose fewer groups.");
  using Op = Frame::GroupOp;
  const auto op = args[3] == "Sum" ? Op::Sum : args[3] == "Mean" ? Op::Mean : Op::Median;
  const auto result = frame.pivot_table(args[0], args[1], args[2], op);
  // The grid displays features only. Keep the pivot row key visible and first.
  Args names{args[0]};
  for (const auto& feature : result.features()) names.push_back(feature);
  return result.labels().reset(args[0]).features(names);
}

// The statistic names a form offers for a group, in the order shown.
inline const std::array<std::pair<const char*, pluss::table::GroupOp>, 10>& group_statistics() {
  using Op = pluss::table::GroupOp;
  static const std::array<std::pair<const char*, Op>, 10> all{{
      {"Sum", Op::Sum}, {"Mean", Op::Mean}, {"Median", Op::Median}, {"Min", Op::Min}, {"Max", Op::Max},
      {"Std", Op::Std}, {"Var", Op::Var}, {"Count", Op::Count}, {"Distinct", Op::Ndistinct}, {"Mode", Op::Mode}}};
  return all;
}
inline pluss::table::GroupOp group_statistic(const std::string& name) {
  for (const auto& [label, op] : group_statistics()) if (name == label) return op;
  throw pluss::Error("Invalid operation option");
}
inline std::vector<std::string> group_statistic_names() {
  std::vector<std::string> names;
  for (const auto& entry : group_statistics()) names.emplace_back(entry.first);
  return names;
}
inline std::string lowered(std::string text) {
  for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return text;
}

inline Args models_choices() { return {models::kinds.begin(), models::kinds.end()}; }

// Field order is the persisted argument order. Give incompatible revisions a new ID.
inline const std::vector<Operation>& registry() {
  using Tie = pluss::table::RankTieRule;
  static constexpr Category clean_text{"clean_text", "Text › Clean"};
  static constexpr Category columns{"columns", "Columns"};
  static constexpr Category rows{"rows", "Rows"};
  static constexpr Category missing{"missing", "Missing values"};
  static constexpr Category nonfinite{"nonfinite", "Nonfinite values"};
  static constexpr Category summaries{"summaries", "Summaries"};
  static constexpr Category ranking{"ranking", "Ranking"};
  static constexpr Category reshape{"reshape", "Reshape"};
  static constexpr Category statistics{"statistics", "Statistics › By group"};
  static constexpr Category stat_tables{"stat_tables", "Statistics › Tables"};
  static constexpr Category model_tools{"models", "Models › Regression"};
  static constexpr Category model_columns{"model_columns", "Models › Predictions"};
  static constexpr Category classify_tools{"classification", "Models › Classification"};
  static constexpr Category forecast_tools{"forecast", "Models › Forecast"};
  static constexpr Category ts_rolling{"ts_rolling", "Time series › Rolling"};
  static constexpr Category ts_cumulative{"ts_cumulative", "Time series › Cumulative"};
  static constexpr Category ts_changes{"ts_changes", "Time series › Changes"};
  static constexpr Category ts_resample{"ts_resample", "Time series › Resample by date"};
  static constexpr Category dates{"dates", "Dates"};
  static constexpr Category numbers{"numbers", "Numbers"};
  static constexpr Category text_tools{"text_tools", "Text › Transform"};

  static const Field number{Input::Numeric, "Numeric column"}, text{Input::Text, "Text column"},
      name{Input::Name, "New column name"}, periods{Input::Positive, "Periods"},
      count{Input::Positive, "Number of rows"}, column{Input::Column, "Column"},
      group{Input::Column, "Group by", {}, false, "dimension"}, measure{Input::Column, "Measure", {}, true, "measure"},
      numeric_measure{Input::Numeric, "Numeric measure", {}, true, "measure"},
      replacement{Input::Number, "Replacement"},
      order{Input::Choice, "Highest first", {"Highest first", "Lowest first"}, false, "flag"},
      date_column{Input::TimeColumn, "Date column"}, key_columns{Input::Columns, "Key columns"};
  static const std::vector<Operation> entries{
    {"trim", clean_text, "Trim whitespace", "column", {text, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).strip()); }},
    {"upper", clean_text, "Uppercase", "column", {text, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).upper()); }},
    {"lower", clean_text, "Lowercase", "column", {text, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).lower()); }},
    {"rename", columns, "Rename column", "table", {column, name},
     [](const Frame& f, const Args& a) { return f.rename(a[0], a[1]); }},
    {"drop_column", columns, "Remove column", "table", {column},
     [](const Frame& f, const Args& a) {
       if (f.nfeatures() == 1) throw pluss::Error("Keep at least one column");
       return f.drop(a);
     }},
    {"to_number", columns, "Convert to number", "column",
     {text, name, option(Input::Choice, "Unreadable values", "Refuse", {"Refuse", "Make missing"})},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       const auto converted = source.cast().series();
       if (converted.nnull() > source.nnull() && (a.size() < 3 || a[2] != "Make missing"))
         throw pluss::Error("Some values cannot be converted to numbers. Choose Make missing to read them as missing values, or clean the text first.");
       return f.assign(a[1], converted);
     }},
    // Any column becomes text; the table layer's cast decides how (numbers as written, dates in ISO form, text as it is).
    {"to_text", columns, "Convert to text", "column", {column, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).cast().note()); }},
    // Two columns become one text column, side by side with a separator between (a first and a last name become a full name).
    {"join_text", columns, "Join two columns as text", "column",
     {column, {Input::Column, "Second column"}, name, option(Input::Literal, "Separator", " ")},
     [](const Frame& f, const Args& a) {
       // A row is missing when either part is missing; the text of the other part is not shown on its own.
       const auto first = f.features(a[0]).cast().note(), second = f.features(a[1]).cast().note();
       const auto present = (first.notnull() & second.notnull()).as_series();
       return f.assign(a[2], pluss::table::Shelf(first.as_note() + std::string_view(a[3]) + second.as_note(), present));
     }},
    {"calculate", columns, "Add a number to a column", "column",
     {number, name, {Input::Choice, "Calculation", {"add", "subtract", "multiply", "divide"}, false, "arithmetic"},
      {Input::Number, "Number"}},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       const auto amount = numeric(a[3]);
       if (a[2] == "add") return f.assign(a[1], source + amount);
       if (a[2] == "subtract") return f.assign(a[1], source - amount);
       if (a[2] == "multiply") return f.assign(a[1], source * amount);
       if (amount == 0.0) throw pluss::Error("Cannot divide by zero");
       return f.assign(a[1], source / amount);
     }},
    {"sort", rows, "Sort rows", "table",
     {column, {Input::Choice, "Ascending", {"Ascending", "Descending"}, false, "flag"},
      {Input::Choice, "Nulls last", {"Last", "First"}, false, "flag"}},
     [](const Frame& f, const Args& a) {
       return f.arrange(std::array<std::string_view, 1>{a[0]}, a[1] == "Ascending", a[2] == "Last");
     }},
    {"duplicates", rows, "Remove duplicate rows", "table", {},
     [](const Frame& f, const Args&) { return f.drop_duplicates(); }},
    {"fill_null", missing, "Fill nulls", "table", {column, {Input::Literal, "Replacement", {}, false, {}, 0}},
     [](const Frame& f, const Args& a) {
       const auto kind = f.features(a[0]).kind();
       const std::array<std::string_view, 1> selected{a[0]};
       if (kind == pluss::table::ShelfKind::Series) return f.fillnull(numeric(a[1]), selected);
       if (kind == pluss::table::ShelfKind::Note) return f.fillnull(std::string_view(a[1]), selected);
       if (kind == pluss::table::ShelfKind::Timeline) return f.fillnull(calendar_date(a[1]), selected);
       throw pluss::Error("Choose a number, boolean, text or date column");
     }},
    {"drop_null", missing, "Remove rows with nulls", "table", {column},
     [](const Frame& f, const Args& a) { return f.dropnull(a); }},
    {"ffill", missing, "Fill from previous row", "column", {column, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ffill()); }},
    {"bfill", missing, "Fill from next row", "column", {column, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).bfill()); }},
    {"interpolate", missing, "Linear interpolation", "column", {number, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).interp()); }},
    {"drop_nan", nonfinite, "Remove rows with NaN", "table", {number},
     [](const Frame& f, const Args& a) { return f.dropnan(a); }},
    {"drop_inf", nonfinite, "Remove rows with infinity", "table", {number},
     [](const Frame& f, const Args& a) { return f.dropinf(a); }},
    {"fill_nan", nonfinite, "Replace NaN", "table", {number, replacement},
     [](const Frame& f, const Args& a) { return f.fillnan(numeric(a[1]), Args{a[0]}); }},
    {"fill_inf", nonfinite, "Replace infinity", "table", {number, replacement},
     [](const Frame& f, const Args& a) { return f.fillinf(numeric(a[1]), Args{a[0]}); }},
    {"replace_number", columns, "Replace number", "column",
     {number, name, {Input::Number, "Find"}, replacement},
     [](const Frame& f, const Args& a) {
       return f.assign(a[1], f.features(a[0]).replace(numeric(a[2]), numeric(a[3])));
     }},
    {"replace_text", clean_text, "Replace text", "column",
     {text, name, {Input::Literal, "Find"}, option(Input::Literal, "Replacement", "")},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).replace(a[2], a[3])); }},
    {"group_count", summaries, "Count non-null by group", "table", {group, measure},
     [](const Frame& f, const Args& a) { return f.group().by(a[0]).count(a[1]); }},
    {"group_distinct", summaries, "Count distinct by group", "table", {group, measure},
     [](const Frame& f, const Args& a) { return f.group().by(a[0]).ndistinct(a[1]); }},
    {"group_summary", summaries, "Numeric summary by group", "table",
     {group, measure, {Input::Choice, "Statistic", {"sum", "mean", "median", "min", "max", "count", "distinct"}, false, "aggregation"}},
     [](const Frame& f, const Args& a) { return summarize_by(f, {a[0]}, a[1], a[2]); }},
    {"rank", ranking, "Rank", "column", {number, name, order, option(Input::Choice, "Missing values", "Keep", {"Keep", "First", "Last"})}, rank<Tie::Average>},
    {"dense_rank", ranking, "Dense rank", "column", {number, name, order, option(Input::Choice, "Missing values", "Keep", {"Keep", "First", "Last"})}, rank<Tie::Dense>},
    {"pct_rank", ranking, "Percentage rank", "column", {number, name, order, option(Input::Choice, "Missing values", "Keep", {"Keep", "First", "Last"})}, rank<Tie::Average, true>},
    {"top", ranking, "Top rows", "table", {number, count},
     [](const Frame& f, const Args& a) { return f.top(a[0], positive(a[1])); }},
    {"bottom", ranking, "Bottom rows", "table", {number, count},
     [](const Frame& f, const Args& a) { return f.bottom(a[0], positive(a[1])); }},
    {"pivot", reshape, "Pivot table", "table",
     {{Input::Column, "Rows", {}, false, "dimension"},
      {Input::Column, "Columns", {}, true, "dimension"}, {Input::Numeric, "Values", {}, true, "measure"},
      {Input::Choice, "Aggregation", {"Sum", "Mean", "Median"}, false, "aggregation"}}, pivot},
    {"group_std", statistics, "Standard deviation by group", "table", {group, numeric_measure},
     [](const Frame& f, const Args& a) { return f.group().by(a[0]).std(a[1]); }},
    {"group_var", statistics, "Variance by group", "table", {group, numeric_measure},
     [](const Frame& f, const Args& a) { return f.group().by(a[0]).var(a[1]); }},
    {"rolling_mean", ts_rolling, "Moving average", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().rolling(positive(a[2]))); }},
    {"lag", ts_changes, "Lag", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().lag(positive(a[2]))); }},
    {"lead", ts_changes, "Lead", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().lead(positive(a[2]))); }},
    {"diff", ts_changes, "Difference", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().diff(positive(a[2]))); }},
    {"cumsum", ts_cumulative, "Running sum", "column", {number, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).cumsum()); }},
    {"cummin", ts_cumulative, "Running minimum", "column", {number, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).cummin()); }},
    {"cummax", ts_cumulative, "Running maximum", "column", {number, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).cummax()); }},
    {"cumprod", ts_cumulative, "Running product", "column", {number, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).cumprod()); }},
    {"returns", ts_changes, "Percentage change", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().returns(positive(a[2]))); }},
    {"log_returns", ts_changes, "Log return", "column", {number, name, periods},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).ts().log_returns(positive(a[2]))); }},
    {"expanding", ts_rolling, "Expanding statistic", "column",
     {number, name, {Input::Choice, "Statistic", {"Mean", "Sum", "Minimum", "Maximum", "Standard deviation"}}},
     [](const Frame& f, const Args& a) {
       using W = pluss::table::WindowStatistic;
       const auto stat = a[2] == "Mean" ? W::Mean : a[2] == "Sum" ? W::Sum : a[2] == "Minimum" ? W::Minimum
                         : a[2] == "Maximum" ? W::Maximum : W::Std;
       return f.assign(a[1], f.features(a[0]).ts().expanding(stat));
     }},
    {"ewm", ts_rolling, "Exponential moving average", "column",
     {number, name, {Input::Number, "Smoothing (0 to 1)"}},
     [](const Frame& f, const Args& a) {
       const double alpha = numeric(a[2]);
       if (!(alpha > 0.0 && alpha <= 1.0)) throw pluss::Error("Smoothing must be above 0 and at most 1");
       return f.assign(a[1], f.features(a[0]).ts().ewm(alpha));
     }},
    // Dates
    {"to_date", dates, "Convert to date", "column", {text, name},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       const auto converted = source.cast().timeline();
       if (converted.nnull() > source.nnull())
         throw pluss::Error("Some values cannot be read as dates. Clean the text first.");
       return f.assign(a[1], converted);
     }},
    {"date_part", dates, "Date part", "column",
     {date_column, name, {Input::Choice, "Part", {"Year", "Quarter", "Month", "Month name", "Year and month", "Week", "Day of month",
        "Day of year", "Weekday number", "Weekday name", "Is weekend", "Is leap year", "Hour", "Minute", "Second"}}},
     [](const Frame& f, const Args& a) {
       const auto t = f.features(a[0]).tl();
       const auto& part = a[2];
       if (part == "Year") return f.assign(a[1], t.year());
       if (part == "Quarter") return f.assign(a[1], t.quarter());
       if (part == "Month") return f.assign(a[1], t.month());
       if (part == "Month name") return f.assign(a[1], t.month_name());
       if (part == "Year and month") return f.assign(a[1], t.fmt("%Y-%m"));
       if (part == "Week") return f.assign(a[1], t.week());
       if (part == "Day of month") return f.assign(a[1], t.day());
       if (part == "Day of year") return f.assign(a[1], t.yearday());
       if (part == "Weekday number") return f.assign(a[1], t.weekday());
       if (part == "Weekday name") return f.assign(a[1], t.weekday_name());
       if (part == "Is weekend") return f.assign(a[1], t.weekend());
       if (part == "Is leap year") return f.assign(a[1], t.leap());
       if (part == "Hour") return f.assign(a[1], t.hour());
       if (part == "Minute") return f.assign(a[1], t.minute());
       return f.assign(a[1], t.second());
     }},
    {"fiscal_part", dates, "Fiscal period", "column",
     {date_column, name, {Input::Choice, "Part", {"Fiscal year", "Fiscal quarter", "Fiscal month"}},
      option(Input::Choice, "Year starts in", "January", {"January", "February", "March", "April", "May", "June", "July", "August",
                                                           "September", "October", "November", "December"})},
     [](const Frame& f, const Args& a) {
       static const std::array<std::string_view, 12> months{"January", "February", "March", "April", "May", "June", "July", "August",
                                                            "September", "October", "November", "December"};
       const auto first = std::find(months.begin(), months.end(), a.size() > 3 ? a[3] : "January") - months.begin() + 1;
       const auto t = f.features(a[0]).tl();
       const auto month = t.month().as_series();
       const auto fiscal_month = (month - static_cast<double>(first) + 12.0).remainder(12.0) + 1.0;
       // A fiscal period is a whole number, of the same type as the year it comes from.
       const auto year = t.year().as_series();
       const auto whole = [&](const pluss::Series& value) { return f.assign(a[1], value.to(year.scalar_type())); };
       if (a[2] == "Fiscal month") return whole(fiscal_month);
       if (a[2] == "Fiscal quarter") return whole((fiscal_month - 1.0).floor_divide(3.0) + 1.0);
       return whole(first == 1 ? year : (year + 1.0).where(month >= static_cast<double>(first), year));
     }},
    // Cleaning
    {"duplicates_by", rows, "Remove duplicates by key", "table",
     {key_columns, {Input::Choice, "Keep", {"First", "Last"}}},
     [](const Frame& f, const Args& a) {
       const auto keys = column_list(a[0], f.features());
       return f.drop_duplicates(keys, a[1] == "First", a[1] == "Last");
     }},
    {"round_number", numbers, "Round", "column", {number, name, {Input::Number, "Decimal places"}},
     [](const Frame& f, const Args& a) {
       const double places = numeric(a[2]);
       if (places != std::floor(places) || places < -EditorPolicy::max_round_places || places > EditorPolicy::max_round_places)
         throw pluss::Error("Enter a whole number of decimal places");
       return f.assign(a[1], f.features(a[0]).round(static_cast<std::int64_t>(places)));
     }},
    {"clip_number", numbers, "Limit to a range", "column", {number, name, {Input::Number, "Lowest"}, {Input::Number, "Highest"}},
     [](const Frame& f, const Args& a) {
       const double low = numeric(a[2]), high = numeric(a[3]);
       if (low > high) throw pluss::Error("The lowest value cannot exceed the highest");
       return f.assign(a[1], f.features(a[0]).clip(low, high));
     }},
    {"math", numbers, "Absolute value, log or exponential", "column",
     {number, name, {Input::Choice, "Function", {"Absolute value", "Natural log", "Exponential"}}},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       return f.assign(a[1], a[2] == "Absolute value" ? source.abs() : a[2] == "Natural log" ? source.log() : source.exp());
     }},
    {"zscore", numbers, "Standardise (z-score)", "column", {number, name},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       const double spread = scalar(source.std());
       if (!(spread > 0.0)) throw pluss::Error("The column has no spread to standardise");
       return f.assign(a[1], (source - scalar(source.mean())) / spread);
     }},
    {"min_max", numbers, "Scale to 0 through 1", "column", {number, name},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       const double low = scalar(source.min()), high = scalar(source.max());
       if (!(high > low)) throw pluss::Error("The column has no range to scale");
       return f.assign(a[1], (source - low) / (high - low));
     }},
    {"text_case", text_tools, "Title case", "column", {text, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).titlecase()); }},
    {"text_length", text_tools, "Text length", "column", {text, name},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).length()); }},
    {"text_matches", text_tools, "Text matches pattern", "column", {text, name, {Input::Literal, "Pattern"}},
     [](const Frame& f, const Args& a) { return f.assign(a[1], f.features(a[0]).matches(a[2])); }},
    {"resample", ts_resample, "Resample by date", "table",
     {date_column, {Input::Choice, "Period", {"Hour", "Day", "Week", "Month", "Year"}, false, "flag"},
      {Input::Choice, "Aggregation", {"Mean", "Sum", "Min", "Max", "First", "Last", "Count"}, false, "aggregation"}},
     [](const Frame& f, const Args& a) {
       static const std::array<std::pair<const char*, const char*>, 5> periods{{{"Hour", "h"}, {"Day", "D"}, {"Week", "W"}, {"Month", "MS"}, {"Year", "YS"}}};
       using Op = pluss::subsp::stats::ts::ResampleOp;
       static const std::array<std::pair<const char*, Op>, 7> ops{{{"Mean", Op::Mean}, {"Sum", Op::Sum}, {"Min", Op::Min}, {"Max", Op::Max}, {"First", Op::First}, {"Last", Op::Last}, {"Count", Op::Count}}};
       const char* freq = nullptr;
       for (const auto& [label, code] : periods) if (a[1] == label) freq = code;
       Op op = Op::Mean;
       for (const auto& [label, value] : ops) if (a[2] == label) op = value;
       // Periods are read in date order, so the rows need not be sorted first.
       return labelled(f.arrange(std::array<std::string_view, 1>{a[0]}, true, true).ts().resample(a[0], freq, op), a[0]);
     }},
    {"split_text", text_tools, "Split text into columns", "table",
     {text, {Input::Literal, "Separator"}, {Input::Name, "Name prefix"}},
     [](const Frame& f, const Args& a) {
       const auto parts = f.features(a[0]).split(a[1], -1, a[2]);
       auto out = f;
       for (const auto& part : parts.features()) out = out.assign(part, parts.features(part));
       return out;
     }},
    {"extract_text", text_tools, "Extract text by pattern", "table",
     {text, {Input::Literal, "Pattern with groups, e.g. (\\d+)-(\\w+)"}, {Input::Name, "Name prefix"}},
     [](const Frame& f, const Args& a) {
       const auto found = f.features(a[0]).extract(a[1]);
       auto out = f;
       for (const auto& part : found.features()) out = out.assign(a[2] + "_" + part, found.features(part));
       return out;
     }},
    {"bucketize", numbers, "Group into ranges", "column",
     {number, name, {Input::Literal, "Range edges, comma separated"}, option(Input::Literal, "Range names, comma separated", "")},
     [](const Frame& f, const Args& a) {
       const auto edges = number_list(a[2]);
       const auto bucket = f.features(a[0]).bucketize(edges);
       if (a.size() < 4 || a[3].empty()) return f.assign(a[1], bucket);
       // Names for the ranges: one for each pair of edges, in order. A value outside every range stays missing.
       Args names;
       std::string item;
       std::istringstream in(a[3]);
       while (std::getline(in, item, ',')) {
         const auto first = item.find_first_not_of(' '), last = item.find_last_not_of(' ');
         names.push_back(first == std::string::npos ? std::string() : item.substr(first, last - first + 1));
       }
       if (names.size() + 1 != edges.size()) throw pluss::Error("Give one name for each range: " + std::to_string(edges.size() - 1) + " names for these edges");
       const auto positions = bucket.as_series().items<double>();
       std::vector<std::string> text;
       text.reserve(positions.size());
       for (const double position : positions) text.push_back(std::isfinite(position) ? names.at(static_cast<std::size_t>(position)) : std::string());
       return f.assign(a[1], pluss::table::Shelf(pluss::make_note(text), bucket.isnull().as_series().eq(0.0)));
     }},
    {"unstack", reshape, "Unstack rows into columns", "table",
     {{Input::Columns, "Columns that identify a row"}, {Input::Column, "Column holding the names"}, {Input::Column, "Column holding the values"}},
     [](const Frame& f, const Args& a) {
       const auto ids = column_list(a[0], f.features());
       if (std::find(ids.begin(), ids.end(), a[1]) != ids.end() || std::find(ids.begin(), ids.end(), a[2]) != ids.end() || a[1] == a[2])
         throw pluss::Error("Choose different columns for rows, names and values");
       Args used = ids;
       used.push_back(a[1]);
       used.push_back(a[2]);
       Frame::SetLabelOptions keys;
       keys.features = ids;
       keys.features.push_back(a[1]);
       keys.drop = true;
       keys.verify = false;
       keys.sort = false;
       Frame::ResetLabelOptions back;
       back.names = ids;
       const auto wide = f.features(used).labels().set(keys).unstack(a[1]).labels().reset(back);
       Args order = ids;
       for (const auto& name : wide.features())
         if (std::find(ids.begin(), ids.end(), name) == ids.end()) order.push_back(name);
       return wide.features(order);
     }},
    {"to_duration", columns, "Convert to duration", "column", {text, name},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       pluss::table::Shelf converted;
       try { converted = source.cast().duration(); }
       catch (const pluss::Error&) { throw pluss::Error("Some values cannot be converted to durations. Durations are whole numbers of nanoseconds."); }
       if (converted.nnull() > source.nnull()) throw pluss::Error("Some values cannot be converted to durations");
       return f.assign(a[1], converted);
     }},
    {"pad_text", text_tools, "Pad text to a width", "column",
     {text, name, {Input::Positive, "Width"}, {Input::Choice, "Align", {"Left", "Right", "Center"}, false, "flag"},
      {Input::Literal, "Fill character"}},
     [](const Frame& f, const Args& a) {
       if (a[4].size() != 1) throw pluss::Error("Fill character must be a single character");
       using Align = pluss::table::TextAlign;
       const auto align = a[3] == "Left" ? Align::Left : a[3] == "Right" ? Align::Right : Align::Center;
       return f.assign(a[1], f.features(a[0]).pad(positive(a[2]), align, a[4][0]));
     }},
    {"group_stats", summaries, "Summarize groups", "table",
     {{Input::Columns, "Group by"}, {Input::Columns, "Measures"}, {Input::Choice, "Statistic", group_statistic_names(), false, "aggregation"},
      option(Input::Choice, "Sort groups", "No", {"No", "Yes"}),
      option(Input::Choice, "Groups with missing keys", "Leave out", {"Leave out", "Keep"})},
     [](const Frame& f, const Args& a) {
       const auto keys = column_list(a[0], f.features());
       const auto measures = column_list(a[1], f.features());
       for (const auto& measure : measures)
         if (std::find(keys.begin(), keys.end(), measure) != keys.end())
           throw pluss::Error("Choose measures that are not group columns");
       const auto op = group_statistic(a[2]);
       std::vector<Frame::GroupSpec> specs;
       for (const auto& measure : measures) specs.push_back({measure + "_" + lowered(a[2]), measure, op});
       return f.group(Frame::GroupOptions{a[4] == "Leave out", a[3] == "Yes"}).by(keys).agg(specs);
     }},
    {"group_table", summaries, "Summarize with calculations", "table",
     {{Input::Columns, "Group by"}, {Input::Aggregates, "Calculations", group_statistic_names()},
      option(Input::Choice, "Sort groups", "No", {"No", "Yes"}),
      option(Input::Choice, "Groups with missing keys", "Leave out", {"Leave out", "Keep"})},
     [](const Frame& f, const Args& a) {
       const auto keys = column_list(a[0], f.features());
       std::vector<Frame::GroupSpec> specs;
       for (const auto& [measure, statistic] : aggregate_list(a[1], f.features())) {
         if (std::find(keys.begin(), keys.end(), measure) != keys.end())
           throw pluss::Error("Choose calculations on columns that are not group columns");
         specs.push_back({measure + "_" + lowered(statistic), measure, group_statistic(statistic)});
       }
       return f.group(Frame::GroupOptions{a[3] == "Leave out", a[2] == "Yes"}).by(keys).agg(specs);
     }},
    {"group_column", summaries, "Add group statistic column", "column",
     {{Input::Columns, "Group by"}, {Input::Column, "Measure"}, {Input::Choice, "Statistic", group_statistic_names(), false, "aggregation"}, name},
     [](const Frame& f, const Args& a) {
       const auto keys = column_list(a[0], f.features());
       if (std::find(keys.begin(), keys.end(), a[1]) != keys.end()) throw pluss::Error("Choose a measure that is not a group column");
       const auto each = f.group().by(keys).transform(std::vector<Frame::GroupSpec>{{a[3], a[1], group_statistic(a[2])}});
       return f.assign(a[3], each.features(a[3]));
     }},
    {"group_share", summaries, "Share of group total", "column",
     {{Input::Columns, "Group by"}, {Input::Numeric, "Numeric measure"}, name},
     [](const Frame& f, const Args& a) {
       const auto keys = column_list(a[0], f.features());
       if (std::find(keys.begin(), keys.end(), a[1]) != keys.end()) throw pluss::Error("Choose a measure that is not a group column");
       const auto totals = f.group().by(keys).transform(std::vector<Frame::GroupSpec>{{"total", a[1], pluss::table::GroupOp::Sum}});
       return f.assign(a[2], f.features(a[1]) / totals.features("total"));
     }},
    {"rolling_stat", ts_rolling, "Rolling statistic", "column",
     {number, name, periods, {Input::Choice, "Statistic", {"Mean", "Sum", "Min", "Max", "Std", "Var", "Sem", "Skew", "Kurtosis"}, false, "aggregation"},
      option(Input::Positive, "Minimum values in a window", "1"),
      option(Input::Choice, "Window", "Trailing", {"Trailing", "Centered"})},
     [](const Frame& f, const Args& a) {
       using Stat = pluss::table::WindowStatistic;
       static const std::array<std::pair<const char*, Stat>, 9> all{{{"Mean", Stat::Mean}, {"Sum", Stat::Sum}, {"Min", Stat::Minimum},
           {"Max", Stat::Maximum}, {"Std", Stat::Std}, {"Var", Stat::Var}, {"Sem", Stat::Sem}, {"Skew", Stat::Skew}, {"Kurtosis", Stat::Kurtosis}}};
       Stat stat = Stat::Mean;
       for (const auto& [label, value] : all) if (a[3] == label) stat = value;
       pluss::table::WindowOptions window;
       window.min_count = std::min(positive(a[4]), positive(a[2]));
       window.centered = a[5] == "Centered";
       return f.assign(a[1], f.features(a[0]).ts().rolling(positive(a[2]), stat, window));
     }},
    {"sample_rows", rows, "Random sample of rows", "table", {count, {Input::Number, "Seed"}},
     [](const Frame& f, const Args& a) {
       const double seed = numeric(a[1]);
       if (seed < 0.0 || seed != std::floor(seed)) throw pluss::Error("The seed is a whole number from 0");
       return f.sample(positive(a[0]), static_cast<std::uint64_t>(seed));
     }},
    {"stack", reshape, "Stack columns into rows", "table",
     {{Input::Columns, "Columns to stack"}, {Input::Name, "Column for names"}, {Input::Name, "Column for values"}},
     [](const Frame& f, const Args& a) {
       if (a[1] == a[2]) throw pluss::Error("Choose two different names");
       const auto stacked = column_list(a[0], f.features());
       Args kept;
       for (const auto& name : f.features())
         if (std::find(stacked.begin(), stacked.end(), name) == stacked.end()) kept.push_back(name);
       return f.lengthen(kept, stacked, a[1], a[2]);
     }},
    // Statistics tables
    {"describe", stat_tables, "Describe numeric columns", "table", {},
     [](const Frame& f, const Args&) { return labelled(numeric_columns(f).describe(), "statistic"); }},
    {"correlation", stat_tables, "Correlation matrix", "table",
     {{Input::Choice, "Method", {"Pearson", "Spearman", "Kendall"}}},
     [](const Frame& f, const Args& a) {
       using M = pluss::table::DataFrame::CorrMethod;
       const auto method = a[0] == "Pearson" ? M::Pearson : a[0] == "Spearman" ? M::Spearman : M::KendallTau;
       return labelled(numeric_columns(f).corr(method), "column");
     }},
    {"covariance", stat_tables, "Covariance matrix", "table", {},
     [](const Frame& f, const Args&) { return labelled(numeric_columns(f).covar(), "column"); }},
    {"percentiles", stat_tables, "Percentile table", "table", {{Input::Literal, "Points between 0 and 1, comma separated"}},
     [](const Frame& f, const Args& a) {
       const auto points = number_list(a[0]);
       for (const double point : points)
         if (!(point >= 0.0 && point <= 1.0)) throw pluss::Error("Each point must be between 0 and 1");
       return labelled(numeric_columns(f).percentiles(points), "percentile");
     }},
    {"frequency", stat_tables, "Frequency table", "table",
     {column, option(Input::Choice, "Missing values", "Leave out", {"Leave out", "Count"}),
      option(Input::Choice, "Order", "Most frequent first", {"Most frequent first", "Least frequent first"}),
      option(Input::Choice, "Rows shown", "All", {"All", "Top 10", "Top 20"})},
     [](const Frame& f, const Args& a) {
       pluss::table::ShelfFreqOptions options;
       options.dropnull = a[1] == "Leave out";
       options.ascending = a[2] == "Least frequent first";
       options.top = a[3] == "All" ? 0 : a[3] == "Top 10" ? 10 : 20;
       return labelled(f.features(a[0]).freq(options).framerize("count"), a[0]);
     }},
    // Regression models: the same form for the tables and the columns, so a model is described once.
    {"regress", model_tools, "Regression coefficients", "table",
     {{Input::Numeric, "Response"}, {Input::Columns, "Predictors"}, {Input::Choice, "Model", models_choices()},
      option(Input::Positive, "Polynomial degree", "2"), option(Input::Literal, "Quantile", "0.5"),
      option(Input::Literal, "Confidence level", "0.95"),
      option(Input::Choice, "Standard errors", "Classical", Args{models::error_kinds.begin(), models::error_kinds.end()})},
     [](const Frame& f, const Args& a) { return models::coefficients(models::fit(f, model_spec(f, a, 3))); }},
    {"regress_fit", model_tools, "Regression fit statistics", "table",
     {{Input::Numeric, "Response"}, {Input::Columns, "Predictors"}, {Input::Choice, "Model", models_choices()},
      option(Input::Positive, "Polynomial degree", "2"), option(Input::Literal, "Quantile", "0.5"),
      option(Input::Literal, "Confidence level", "0.95"),
      option(Input::Choice, "Standard errors", "Classical", Args{models::error_kinds.begin(), models::error_kinds.end()})},
     [](const Frame& f, const Args& a) { return models::statistics(models::fit(f, model_spec(f, a, 3))); }},
    {"regress_fitted", model_columns, "Add regression fitted values", "column",
     {{Input::Numeric, "Response"}, {Input::Columns, "Predictors"}, {Input::Choice, "Model", models_choices()}, name,
      option(Input::Positive, "Polynomial degree", "2"), option(Input::Literal, "Quantile", "0.5"),
      option(Input::Literal, "Confidence level", "0.95"),
      option(Input::Choice, "Standard errors", "Classical", Args{models::error_kinds.begin(), models::error_kinds.end()})},
     [](const Frame& f, const Args& a) {
       const auto fit = models::fit(f, model_spec(f, [&] { Args b(a.begin(), a.begin() + 3); b.insert(b.end(), a.begin() + 4, a.end()); return b; }(), 3));
       return f.assign(a[3], models::column(fit.fitted, fit.used));
     }},
    {"regress_residual", model_columns, "Add regression residuals", "column",
     {{Input::Numeric, "Response"}, {Input::Columns, "Predictors"}, {Input::Choice, "Model", models_choices()}, name,
      option(Input::Positive, "Polynomial degree", "2"), option(Input::Literal, "Quantile", "0.5"),
      option(Input::Literal, "Confidence level", "0.95"),
      option(Input::Choice, "Standard errors", "Classical", Args{models::error_kinds.begin(), models::error_kinds.end()})},
     [](const Frame& f, const Args& a) {
       const auto fit = models::fit(f, model_spec(f, [&] { Args b(a.begin(), a.begin() + 3); b.insert(b.end(), a.begin() + 4, a.end()); return b; }(), 3));
       return f.assign(a[3], models::column(fit.residual, fit.used));
     }},
    // Classification: logistic regression of a column of classes (0 and 1, or any few values), scored against it.
    {"classify_score", classify_tools, "Scores", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::scores(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_coefficients", classify_tools, "Coefficients", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::class_coefficients(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_matrix", classify_tools, "Confusion matrix", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::confusion(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_classes", classify_tools, "By class", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::by_class(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_report", classify_tools, "Full scores", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::report_scores(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_tests", classify_tools, "Tests", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::report_tests(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_rates", classify_tools, "Rates by class", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::report_classes(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_calibration", classify_tools, "Calibration", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::report_calibration(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_roc", classify_tools, "ROC curve", "table",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) { return models::roc(models::classify(f, classification_spec(f, a), numeric(a[2]))); }},
    {"classify_probability", model_columns, "Add predicted probability", "column",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, name, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) {
       const auto scored = models::classify(f, classification_spec(f, a), numeric(a[3]));
       return f.assign(a[2], models::column(scored.probability, scored.used));
     }},
    {"classify_class", model_columns, "Add predicted class", "column",
     {{Input::Numeric, "Response (classes)"}, {Input::Columns, "Predictors"}, name, option(Input::Literal, "Threshold", "0.5")},
     [](const Frame& f, const Args& a) {
       const auto scored = models::classify(f, classification_spec(f, a), numeric(a[3]));
       return f.assign(a[2], models::column(scored.klass, scored.used));
     }},
    // Forecasting: the seasonal parts of a column and its next periods, for a table with one row per period in date order.
    {"seasonal_parts", forecast_tools, "Trend and seasonal parts", "table",
     {number, {Input::Positive, "Periods in a season"},
      option(Input::Choice, "Seasonal effect", "Additive", {"Additive", "Multiplicative"}),
      option(Input::Literal, "Column name prefix", "Sales")},
     [](const Frame& f, const Args& a) {
       return forecast::decompose(f, a[0], positive(a[1]), a[2] == "Multiplicative", a[3]);
     }},
    {"forecast", forecast_tools, "Forecast next periods", "table",
     {date_column, number, option(Input::Choice, "Frequency", "Month", Args{forecast::frequencies.begin(), forecast::frequencies.end()}),
      {Input::Positive, "Periods ahead"}, option(Input::Literal, "Periods in a season (0 for none)", "12"),
      option(Input::Literal, "Confidence level", "0.95"),
      option(Input::Literal, "Autoregressive order", "1"), option(Input::Literal, "Differences", "1"),
      option(Input::Literal, "Moving-average order", "1"), option(Input::Literal, "Seasonal differences", "1"),
      option(Input::Literal, "Seasonal moving-average order", "1")},
     [](const Frame& f, const Args& a) {
       forecast::Spec spec;
       spec.date = a[0];
       spec.value = a[1];
       spec.frequency = a[2];
       spec.ahead = positive(a[3]);
       spec.season = std::stoll(a[4]);
       spec.level = numeric(a[5]);
       spec.p = std::stoll(a[6]);
       spec.d = std::stoll(a[7]);
       spec.q = std::stoll(a[8]);
       spec.seasonal_d = std::stoll(a[9]);
       spec.seasonal_q = std::stoll(a[10]);
       return forecast::extend(f, spec);
     }},
    {"shape", stat_tables, "Skewness and kurtosis", "table", {{Input::Numeric, "Numeric column"}},
     [](const Frame& f, const Args& a) {
       const auto source = f.features(a[0]);
       return Frame({{"column", pluss::table::Shelf(pluss::make_note({a[0]}))},
                     {"skewness", pluss::table::Shelf(pluss::make_series({scalar(source.skew())}))},
                     {"kurtosis", pluss::table::Shelf(pluss::make_series({scalar(source.kurtosis())}))}});
     }},
  };
  return entries;
}

inline Frame date_filter(const Frame& frame, const std::string& name, std::string_view value) {
  using Compare = pluss::table::ShelfBinaryCompareOp;
  if (value.empty()) return frame;   // an empty selection keeps every row, as in a number range
  const auto split = value.find(EditorPolicy::range_separator);
  if (split == value.npos) throw pluss::Error("Choose a start and end date");
  // Either bound may be blank, as in a number range: an open end keeps everything on that side.
  const auto first = value.substr(0, split), last = value.substr(split + 1);
  if (first.empty() && last.empty()) return frame;
  if (!first.empty() && !last.empty() && calendar_date(first).ticks()[0] > calendar_date(last).ticks()[0])
    throw pluss::Error("End date cannot precede start date");
  const auto after = first.empty() ? frame : frame.filter(frame.features(name).tl().date().compare(calendar_date(first), Compare::Ge));
  return last.empty() ? after : after.filter(after.features(name).tl().date().compare(calendar_date(last), Compare::Le));
}

// Slicer and filter predicates. An empty selection keeps every row.
inline std::vector<std::string> split_list(std::string_view joined) {
  std::vector<std::string> parts;
  if (joined.empty()) return parts;
  std::size_t start = 0;
  for (std::size_t at; (at = joined.find(EditorPolicy::list_separator, start)) != joined.npos; start = at + 1)
    parts.emplace_back(joined.substr(start, at - start));
  parts.emplace_back(joined.substr(start));
  return parts;
}

// A number column picked from a list is read as the text of its values.
inline pluss::table::Shelf as_text(const pluss::table::Shelf& column) {
  return column.kind() == pluss::table::ShelfKind::Series ? column.cast().note() : column;
}

inline Frame list_filter(const Frame& frame, const std::string& name, std::string_view joined) {
  const auto values = split_list(joined);
  if (values.empty()) return frame;
  const auto column = as_text(frame.features(name));
  auto keep = column.eq(values.front());
  for (std::size_t i = 1; i < values.size(); ++i) keep = keep | column.eq(values[i]);
  return frame.filter(keep);
}

// "low/high": either bound may be blank, and both blank keeps every row.
// A column a plot reads as categories is text; a range reads it as the numbers it was.
inline pluss::table::Shelf as_numbers(const pluss::table::Shelf& column) {
  return column.kind() == pluss::table::ShelfKind::Note ? column.cast().series() : column;
}

inline Frame range_filter(const Frame& frame, const std::string& name, std::string_view value) {
  if (value.empty()) return frame;
  const auto split = value.find(EditorPolicy::range_separator);
  if (split == value.npos) throw pluss::Error("Choose a lower and an upper bound");
  const auto low = value.substr(0, split), high = value.substr(split + 1);
  auto kept = low.empty() ? frame : frame.filter(as_numbers(frame.features(name)).ge(numeric(low)));
  return high.empty() ? kept : kept.filter(as_numbers(kept.features(name)).le(numeric(high)));
}

inline const Operation& definition(std::string_view id, const Args& args) {
  const auto& entries = registry();
  const auto op = std::find_if(entries.begin(), entries.end(), [id](auto& item) { return item.id == id; });
  if (op == entries.end()) throw pluss::Error("Unknown operation");
  const auto required = static_cast<std::size_t>(std::count_if(op->fields.begin(), op->fields.end(),
                                                               [](const Field& field) { return !field.optional; }));
  if (args.size() < required || args.size() > op->fields.size()) throw pluss::Error("Invalid operation arguments");
  return *op;
}

// The arguments with every option a step does not carry set to its default.
inline Args complete(const Operation& op, Args args) {
  for (std::size_t i = args.size(); i < op.fields.size(); ++i) args.emplace_back(op.fields[i].initial);
  return args;
}

inline Frame apply(const Frame& frame, std::string_view id, const Args& given) {
  const auto& op = definition(id, given);
  const auto args = complete(op, given);
  const auto& names = frame.features();
  for (std::size_t i = 0; i < args.size(); ++i) {
    const auto& field = op.fields[i];
    const auto& value = args[i];
    if (field.distinct && std::find(args.begin(), args.begin() + i, value) != args.begin() + i)
      throw pluss::Error("Choose distinct columns for this operation");
    if (!(field.optional && field.type == Input::Literal && value.empty()) &&   // an optional text may be left empty
        (field.type == Input::Literal ? value.empty() : value.find_first_not_of(" \t\r\n") == std::string::npos))
      throw pluss::Error("Required field: " + std::string(field.label));
    switch (field.type) {
      case Input::Literal:
        break;
      case Input::Number:
        (void)numeric(value);
        break;
      case Input::Choice:
        if (std::find(field.choices.begin(), field.choices.end(), value) == field.choices.end())
          throw pluss::Error("Invalid operation option");
        break;
      case Input::Positive:
        if (positive(value) > frame.ncases()) throw pluss::Error("Value exceeds the number of rows");
        break;
      case Input::Name:
        // An operation that makes one column from another may name its result after its source, which replaces the source in place.
        if (std::find(names.begin(), names.end(), value) != names.end() &&
            !(op.output == "column" && std::find(args.begin(), args.begin() + i, value) != args.begin() + i))
          throw pluss::Error("Column name already exists");
        break;
      case Input::Columns:
        (void)column_list(value, names);
        break;
      case Input::Aggregates:
        for (const auto& entry : aggregate_list(value, names))
          if (std::find(field.choices.begin(), field.choices.end(), entry.second) == field.choices.end())
            throw pluss::Error("Invalid operation option");
        break;
      default:
        if (std::find(names.begin(), names.end(), value) == names.end())
          throw pluss::Error("Unknown column: " + value);
        const auto kind = frame.features(value).kind();
        if ((field.type == Input::Numeric && kind != pluss::table::ShelfKind::Series) ||
            (field.type == Input::Text && kind != pluss::table::ShelfKind::Note) ||
            (field.type == Input::TimeColumn && kind != pluss::table::ShelfKind::Timeline))
          throw pluss::Error("Incompatible column: " + value);
    }
  }
  return op.run(frame, args);
}

} // namespace pluss::bi::editor::operations
