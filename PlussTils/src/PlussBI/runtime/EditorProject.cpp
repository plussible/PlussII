#include <tuple>
#include <BI_tools/ErrorText.h>
#include <BI_tools/KpiCard.h>
#include <BI_tools/PageIcons.h>
#include <BI_tools/EditorOperations.h>
#include <BI_tools/Breakdown.h>
#include <BI_tools/Ask.h>
#include <pluss/pl/flash.h>
#include <pluss/tils/kit/parallel.h>
#include <pluss/pl/studio.h>
#include <BI_tools/EditorProject.h>
#include "loader/Decompress.h"
#include "loader/SqlDump.h"
#include <BI_tools/Formula.h>
#include <BI_tools/ChartFormat.h>
#include <BI_tools/PlotPicture.h>
#include <pluss/bi/detail/json_lite.h>
#include <pluss/bi/editor_assets.h>
#include <BI_tools/Json.h>
#include "EditorArchive.h"
#include <pluss/codem/series_factory.h>
#include <pluss/coden/note_factory.h>

#include <algorithm>
#include <numeric>
#include <cmath>
#include <array>
#include <cctype>
#include <charconv>
#include <fstream>
#include <functional>
#include <optional>
#include <set>
#include <iomanip>
#include <iterator>
#include <limits>
#include <map>
#include <span>
#include "ShareTemplate.h"
#include "loader/SourceResolver.h"
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace pluss::bi::editor {
namespace {

std::string html_escape(std::string_view value) {
  std::string out;
  for (char c : value) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

// The column as cells show it: dates become ISO text, and a date at midnight UTC reads as the date alone.
pluss::table::Shelf cell_column(const pluss::table::Shelf& column) {
  constexpr std::string_view midnight_utc = "T00:00:00.000000000+00:00";
  return column.kind() == pluss::table::ShelfKind::Timeline ? column.tl().iso().replace(midnight_utc, "") : column;
}

// The text of a cell. A floating-point cell is shown to a few significant digits, enough to read; with `exact` it carries every digit
// the number holds, for text that is read back as a number or rounded by a number format (a total of billions keeps its cents).
std::string display_value(const pluss::table::Shelf& column, std::int64_t row, bool exact = false) {
  switch (column.kind()) {
    case pluss::table::ShelfKind::Note:
      return std::string(column.as_note().at(row));
    case pluss::table::ShelfKind::Timeline:
      return std::to_string(column.as_timeline().ticks()[static_cast<std::size_t>(row)]);
    case pluss::table::ShelfKind::Duration:
      return std::to_string(column.as_duration().host()[static_cast<std::size_t>(row)]);
    case pluss::table::ShelfKind::Series:
      break;
  }
  const auto& series = column.as_series();
  const auto* data = series.raw_data();
  const auto index = static_cast<std::size_t>(row);
  using Type = pluss::codem::ScalarType;
  auto floating = [](double value, int precision) {
    std::ostringstream out;
    out << std::setprecision(precision) << std::defaultfloat << value;
    return out.str();
  };
  switch (series.scalar_type()) {
    case Type::Bool: return reinterpret_cast<const bool*>(data)[index] ? "true" : "false";
    case Type::Int8: return std::to_string(static_cast<int>(reinterpret_cast<const std::int8_t*>(data)[index]));
    case Type::Int16: return std::to_string(reinterpret_cast<const std::int16_t*>(data)[index]);
    case Type::Int32: return std::to_string(reinterpret_cast<const std::int32_t*>(data)[index]);
    case Type::Int64: return std::to_string(reinterpret_cast<const std::int64_t*>(data)[index]);
    case Type::UInt8: return std::to_string(static_cast<unsigned>(reinterpret_cast<const std::uint8_t*>(data)[index]));
    case Type::UInt16: return std::to_string(reinterpret_cast<const std::uint16_t*>(data)[index]);
    case Type::UInt32: return std::to_string(reinterpret_cast<const std::uint32_t*>(data)[index]);
    case Type::UInt64: return std::to_string(reinterpret_cast<const std::uint64_t*>(data)[index]);
    case Type::Float16: return floating(pluss::codem::float16_to_float(reinterpret_cast<const pluss::codem::Float16*>(data)[index]), 6);
    case Type::BFloat16: return floating(pluss::codem::bfloat16_to_float(reinterpret_cast<const pluss::codem::BFloat16*>(data)[index]), 6);
    case Type::Float32: return floating(reinterpret_cast<const float*>(data)[index], exact ? std::numeric_limits<float>::max_digits10 : 8);
    case Type::Float64: return floating(reinterpret_cast<const double*>(data)[index], exact ? std::numeric_limits<double>::max_digits10 : 12);
    default: throw pluss::Error("PlussBI cannot display this Series type");
  }
}

const NumberFormat& effective_format(const NumberFormat& table,
                                     const std::map<std::string, NumberFormat>& columns,
                                     const std::string& name) {
  const auto found = columns.find(name);
  return found == columns.end() ? table : found->second;
}

// A cell as the grid and cards show it: a number is rounded by its format from every digit it holds, and left as the short
// reading text only when the format changes nothing.
std::string shown_value(const pluss::table::Shelf& column, std::int64_t row, const NumberFormat& format) {
  if (column.kind() != pluss::table::ShelfKind::Series) return display_value(column, row);
  return format_number_text(display_value(column, row, !format_is_general(format)), format);
}

std::string grid_html(const pluss::table::DataFrame& frame, std::int64_t row_limit,
                      const NumberFormat& table_format,
                      const std::map<std::string, NumberFormat>& column_formats) {
  const auto row_count = std::min(frame.ncases(), row_limit);
  const auto column_count = std::min(frame.nfeatures(), EditorPolicy::preview_columns);
  std::vector<pluss::table::Shelf> columns;
  columns.reserve(static_cast<std::size_t>(column_count));
  std::string html = "<div class=\"data-grid\" role=\"region\" aria-label=\"Data preview\" tabindex=\"0\"><table><thead><tr><th scope=\"col\" class=\"row-number\">#</th>";
  for (std::int64_t column = 0; column < column_count; ++column) {
    const auto& name = frame.features()[static_cast<std::size_t>(column)];
    auto values = frame.features(name);
    html += "<th scope=\"col\" title=\"" + html_escape(values.ptype()) + "\">" + html_escape(name) + "</th>";
    columns.push_back(cell_column(values));
  }
  html += "</tr></thead><tbody>";
  for (std::int64_t row = 0; row < row_count; ++row) {
    html += "<tr><th scope=\"row\" class=\"row-number\">" + std::to_string(row + 1) + "</th>";
    for (std::size_t index = 0; index < columns.size(); ++index) {
      const auto& column = columns[index];
      const bool numeric = column.kind() == pluss::table::ShelfKind::Series ||
                           column.kind() == pluss::table::ShelfKind::Duration;
      const bool valid = pluss::table::detail::valid_at(column, row);
      html += "<td class=\"";
      if (numeric) html += "numeric ";
      if (!valid) html += "null-cell";
      html += "\">";
      if (valid) {
        const auto& name = frame.features()[index];
        html += html_escape(shown_value(column, row, effective_format(table_format, column_formats, name)));
      } else html += "<span class=\"null-value\">null</span>";
      html += "</td>";
    }
    html += "</tr>";
  }
  if (row_count == 0) html += "<tr><td class=\"empty-grid\" colspan=\"" +
      std::to_string(column_count + 1) + "\">No rows match this view.</td></tr>";
  html += "</tbody></table></div>";
  return html;
}

std::string json_string(std::string_view value) {
  return '"' + detail::json_escape(value) + '"';
}


std::string settings_json(const std::map<std::string, std::string>& settings) {
  std::string json = "{";
  for (const auto& [key, value] : settings) json += std::string(json.size() > 1 ? "," : "") + json_string(key) + ":" + json_string(value);
  return json + "}";
}
std::string rect_json(const canvas::Rect& box) {   // the numbers are text, as everywhere else a project is saved
  const auto text = [](long value) { return json_string(std::to_string(value)); };
  return "{\"x\":" + text(box.x) + ",\"y\":" + text(box.y) + ",\"w\":" + text(box.w) + ",\"h\":" + text(box.h) + "}";
}
// The style and the pockets of a card, as the fields that follow its box.
std::string pockets_json(const style::Settings& card_style, const pocket::Layout& layout) {
  std::string items;
  for (const auto& item : layout.items)
    items += std::string(items.empty() ? "" : ",") + "{\"id\":" + json_string(item.id) + ",\"kind\":" + json_string(item.kind) + ",\"text\":" + json_string(item.text) +
             ",\"box\":" + rect_json(item.box) + ",\"style\":" + settings_json(item.style) + "}";
  return ",\"cardStyle\":" + settings_json(card_style) + ",\"main\":" + rect_json(layout.main) + ",\"mainStyle\":" + settings_json(layout.main_style) + ",\"pockets\":[" + items + "]";
}

std::string format_json(const NumberFormat& format) {
  return "{\"style\":" + json_string(format.style) +
         ",\"decimals\":" + std::to_string(format.decimals) +
         ",\"grouping\":" + (format.grouping ? "true" : "false") +
         ",\"negativeParentheses\":" + (format.negative_parentheses ? "true" : "false") +
         ",\"currency\":" + json_string(format.currency) +
         ",\"scale\":" + json_string(format.scale) + ",\"showUnit\":" + (format.show_unit ? "true" : "false") + '}';
}

std::string column_formats_json(const std::map<std::string, NumberFormat>& formats) {
  std::string json = "{";
  for (const auto& [name, format] : formats) {
    if (json.size() > 1) json += ',';
    json += json_string(name) + ':' + format_json(format);
  }
  return json + '}';
}

NumberFormat parse_format(const Json& object) {
  if (object.kind != Json::Kind::Object) throw pluss::Error("Invalid number format");
  NumberFormat format;
  const auto* style = object.get("style");
  const auto* decimals = object.get("decimals");
  const auto* grouping = object.get("grouping");
  const auto* negative = object.get("negativeParentheses");
  const auto* currency = object.get("currency");
  const auto* scale = object.get("scale");   // absent in a project saved before scales existed
  const auto* unit = object.get("showUnit");   // absent in a project saved before the letter could be hidden
  if (!style || style->kind != Json::Kind::String || !decimals ||
      decimals->kind != Json::Kind::Other || !grouping ||
      grouping->kind != Json::Kind::Other || !negative ||
      negative->kind != Json::Kind::Other || !currency ||
      currency->kind != Json::Kind::String)
    throw pluss::Error("Invalid number format");
  format.style = style->scalar;
  try {
    std::size_t used = 0;
    format.decimals = std::stoi(decimals->scalar, &used);
    if (used != decimals->scalar.size()) throw pluss::Error("Invalid decimal places");
  } catch (const std::exception&) { throw pluss::Error("Invalid decimal places"); }
  if ((grouping->scalar != "true" && grouping->scalar != "false") ||
      (negative->scalar != "true" && negative->scalar != "false"))
    throw pluss::Error("Invalid number format flags");
  format.grouping = grouping->scalar == "true";
  format.negative_parentheses = negative->scalar == "true";
  format.currency = currency->scalar;
  if (scale) {
    if (scale->kind != Json::Kind::String) throw pluss::Error("Invalid number scale");
    format.scale = scale->scalar;
  }
  if (unit) format.show_unit = unit->scalar != "false";
  validate_number_format(format);
  return format;
}

const Json& required(const Json& object, std::string_view key, Json::Kind kind) {
  const auto* value = object.get(key);
  if (!value || value->kind != kind) throw pluss::Error("Invalid PlussBI project: expected " + std::string(key));
  return *value;
}

std::string required_text(const Json& object, std::string_view key) {
  return required(object, key, Json::Kind::String).scalar;
}

std::uint64_t step_id(const Json& object) {
  const auto value = required_text(object, "id");
  try {
    std::size_t used = 0;
    const auto id = std::stoull(value, &used);
    if (id && used == value.size()) return id;
  } catch (const std::exception&) {}
  throw pluss::Error("Invalid filter step ID");
}

using operations::numeric;

constexpr std::array<std::pair<StepKind, std::string_view>, 13> step_kinds{{
    {StepKind::Filter, "filter"}, {StepKind::Sort, "sort"},
    {StepKind::Columns, "columns"}, {StepKind::FillNull, "fill_null"},
    {StepKind::DropNull, "drop_null"}, {StepKind::Duplicates, "duplicates"},
    {StepKind::Calculate, "calculate"}, {StepKind::Summarize, "summarize"},
    {StepKind::FormulaColumn, "formula_column"}, {StepKind::FormulaMeasure, "formula_measure"},
    {StepKind::Operation, "operation"}, {StepKind::FormulaTable, "formula_table"}, {StepKind::Combine, "append"}}};

std::string_view kind_name(StepKind kind) {
  for (const auto& [value, name] : step_kinds) if (value == kind) return name;
  throw pluss::Error("Unknown project step kind");
}

StepKind parse_kind(std::string_view name) {
  for (const auto& [value, text] : step_kinds) if (text == name) return value;
  throw pluss::Error("Unknown project step kind");
}

// "Time series › Rolling" becomes ["Time series","Rolling"]: the menu nests one level per part.
std::string category_path_json(std::string_view label) {
  std::string json = "[";
  for (bool first = true; !label.empty(); first = false) {
    const auto cut = label.find(EditorPolicy::category_separator);
    json += (first ? "" : ",") + json_string(std::string(label.substr(0, cut)));
    label = cut == std::string_view::npos ? std::string_view{} : label.substr(cut + EditorPolicy::category_separator.size());
  }
  return json + "]";
}

std::string operations_json(std::int64_t rows) {
  using operations::input_names;
  std::string json = "[";
  for (const auto& op : operations::registry()) {
    if (json.size() > 1) json += ',';
    json += "{\"id\":" + json_string(op.id) + ",\"label\":" + json_string(op.label) +
            ",\"category\":" + json_string(op.category.label) +
            ",\"categoryPath\":" + category_path_json(op.category.label) + ",\"categoryId\":" + json_string(op.category.id) + ",\"output\":" + json_string(op.output) +
            ",\"fields\":[";
    for (const auto& field : op.fields) {
      if (json.back() != '[') json += ',';
      json += "{\"type\":" + json_string(input_names.at(static_cast<std::size_t>(field.type))) +
              ",\"label\":" + json_string(field.label);
      if (!field.role.empty()) json += ",\"role\":" + json_string(field.role);
      if (field.value_from) json += ",\"valueFrom\":" + std::to_string(*field.value_from);
      if (field.distinct) json += ",\"distinct\":true";
      if (field.optional) json += ",\"optional\":true,\"initial\":" + json_string(field.initial);
      if (field.type == operations::Input::Positive)
        json += ",\"min\":" + std::to_string(operations::minimum_count) + ",\"max\":" + std::to_string(rows);
      json += ",\"choices\":[";
      for (const auto& choice : field.choices) {
        if (json.back() != '[') json += ',';
        json += json_string(choice);
      }
      json += "]}";
    }
    json += "]}";
  }
  return json + ']';
}

std::string string_list_json(const std::vector<std::string>& values) {
  std::string list = "[";
  for (const auto& value : values) list += (list.size() > 1 ? "," : "") + json_string(value);
  return list + "]";
}

std::string step_json(const ProjectStep& step) {
  std::string result = "{\"id\":" + json_string(std::to_string(step.id)) +
      ",\"kind\":" + json_string(kind_name(step.kind)) +
      ",\"feature\":" + json_string(step.feature) +
      ",\"relation\":" + json_string(step.relation) +
      ",\"value\":" + json_string(step.value) +
      ",\"ascending\":" + (step.ascending ? "true" : "false") +
      ",\"nullsLast\":" + (step.nulls_last ? "true" : "false") +
      ",\"columns\":[";
  for (const auto& column : step.columns) {
    if (result.back() != '[') result += ',';
    result += json_string(column);
  }
  return result + "]}";
}

std::pair<std::vector<ProjectStep>, std::uint64_t> parse_steps(const Json& steps, bool legacy, bool has_kinds) {
  if (steps.kind != Json::Kind::Array || steps.array.size() > EditorPolicy::max_steps)
    throw pluss::Error("Invalid or excessive project steps");
  std::vector<ProjectStep> loaded;
  std::uint64_t next_id = 1;
  for (const auto& item : steps.array) {
    if (item.kind != Json::Kind::Object) throw pluss::Error("Invalid project step");
    const auto id = legacy ? next_id : step_id(item);
    if (std::any_of(loaded.begin(), loaded.end(), [id](const auto& step) { return step.id == id; }) ||
        id == std::numeric_limits<std::uint64_t>::max()) throw pluss::Error("Duplicate or invalid project step ID");
    ProjectStep step{id, StepKind::Filter, required_text(item, "feature"), required_text(item, "relation"),
                     required_text(item, "value")};
    if (has_kinds) {
      step.kind = parse_kind(required_text(item, "kind"));
      const auto& ascending = required(item, "ascending", Json::Kind::Other);
      const auto& nulls_last = required(item, "nullsLast", Json::Kind::Other);
      if ((ascending.scalar != "true" && ascending.scalar != "false") ||
          (nulls_last.scalar != "true" && nulls_last.scalar != "false"))
        throw pluss::Error("Invalid sort settings");
      step.ascending = ascending.scalar == "true";
      step.nulls_last = nulls_last.scalar == "true";
      const auto& names = required(item, "columns", Json::Kind::Array);
      for (const auto& name : names.array) {
        if (name.kind != Json::Kind::String) throw pluss::Error("Invalid selected column");
        step.columns.push_back(name.scalar);
      }
    }
    if (step.kind == StepKind::Operation) (void)operations::definition(step.relation, step.columns);
    loaded.push_back(std::move(step));
    next_id = std::max(next_id, id + 1);
  }
  return {std::move(loaded), next_id};
}

// What two key columns say about each other: which side is unique, and how many rows find no partner. One place
// computes it for the join inspector and for the Relations view.
struct KeyAudit {
  bool left_unique = false, right_unique = false;
  std::int64_t left_orphans = 0, right_orphans = 0, left_missing = 0, right_missing = 0;
  [[nodiscard]] std::string cardinality() const {
    return std::string(left_unique ? "one" : "many") + "-to-" + (right_unique ? "one" : "many");
  }
};

// Paired number keys of different types (a whole-number year beside a decimal one) are put into one type, so rows
// match on value: whole numbers stay whole, and a pair holding a decimal reads as decimals.
void align_key_types(pluss::table::DataFrame& left, pluss::table::DataFrame& right,
                     const std::vector<std::pair<std::string, std::string>>& keys) {
  using pluss::table::ShelfKind;
  for (const auto& [left_name, right_name] : keys) {
    const auto a = left.features(left_name), b = right.features(right_name);
    if (a.kind() != ShelfKind::Series || b.kind() != ShelfKind::Series) continue;
    const auto from = a.as_series().scalar_type(), to = b.as_series().scalar_type();
    if (from == to) continue;
    const auto whole = pluss::codem::dtype_of(from).is_integral() && pluss::codem::dtype_of(to).is_integral();
    const auto common = whole ? pluss::codem::ScalarType::Int64 : pluss::codem::ScalarType::Float64;
    left = left.assign(left_name, a.as_series().to(common));
    right = right.assign(right_name, b.as_series().to(common));
  }
}

KeyAudit audit_keys(const pluss::table::DataFrame& left_input, const pluss::table::DataFrame& right_input,
                    const std::string& left_name, const std::string& right_name,
                    const std::vector<std::pair<std::string, std::string>>& keys) {
  // Every caller audits keys that match on value, so number keys of different types are put into one type here.
  auto left_frame = left_input, right_frame = right_input;
  align_key_types(left_frame, right_frame, keys);
  const pluss::bundle::Nexus pair({{left_name, left_frame}, {right_name, right_frame}});
  std::vector<std::string> left_keys, right_keys;
  for (const auto& [left, right] : keys) { left_keys.push_back(left); right_keys.push_back(right); }
  KeyAudit audit;
  audit.left_unique = pair.validate_keys(left_name, left_keys);
  audit.right_unique = pair.validate_keys(right_name, right_keys);
  using Cardinality = pluss::relational::RelationshipCardinality;
  pluss::relational::Relationship rel;
  rel.name = "selection";
  rel.left_table = left_name;
  rel.right_table = right_name;
  rel.keys = keys;
  rel.cardinality = audit.left_unique ? (audit.right_unique ? Cardinality::OneToOne : Cardinality::OneToMany)
                                      : (audit.right_unique ? Cardinality::ManyToOne : Cardinality::ManyToMany);
  const auto audited = pair.add_relationship(rel).relationship_audit(rel.name);
  const auto number = [&](std::string_view column) {
    return audited.features(column).as_series().items<std::int64_t>().at(0);
  };
  audit.left_orphans = number("left_orphans");
  audit.right_orphans = number("right_orphans");
  audit.left_missing = number("left_missing_keys");
  audit.right_missing = number("right_missing_keys");
  return audit;
}

// Exact ordered schema, independent of source path and display formatting.
std::string schema_json(const pluss::table::DataFrame& frame) {
  std::string result = "[";
  for (const auto& name : frame.features()) {
    if (result.size() > 1) result += ',';
    result += '[' + json_string(name) + ',' + json_string(frame.features(name).ptype()) + ']';
  }
  return result + ']';
}

std::string steps_json(const std::vector<ProjectStep>& steps) {
  std::string result = "[";
  for (const auto& step : steps) {
    if (result.size() > 1) result += ',';
    result += step_json(step);
  }
  return result + ']';
}

bool valid_table_name(std::string_view name) {
  return !name.empty() && std::all_of(name.begin(), name.end(), [](unsigned char c) {
    return std::isalnum(c) || c == '_' || c == '-';
  });
}

constexpr std::array<std::pair<std::string_view, pluss::relational::JoinHow>, 4> join_modes{{
    {"inner", pluss::relational::JoinHow::Inner},
    {"left", pluss::relational::JoinHow::Left},
    {"right", pluss::relational::JoinHow::Right},
    {"outer", pluss::relational::JoinHow::Outer}}};

pluss::relational::JoinHow parse_join_mode(std::string_view name) {
  for (const auto& [label, mode] : join_modes) if (label == name) return mode;
  throw pluss::Error("Choose a supported join type");
}

pluss::table::DataFrame apply_step(pluss::table::DataFrame frame, const ProjectStep& step) {
  if (step.kind == StepKind::Operation) return operations::apply(frame, step.relation, step.columns);
  if (step.kind == StepKind::Columns) {
    if (step.columns.empty()) throw pluss::Error("Select at least one column");
    return frame.features(step.columns);
  }

  if (step.kind == StepKind::FormulaTable) {
    const auto result = evaluate_formula(step.value, frame);
    if (const auto* table = std::get_if<pluss::table::DataFrame>(&result)) return *table;
    throw pluss::Error("A table formula must return a table-shaped range");
  }
  if (step.kind == StepKind::FormulaColumn) {
    if (step.feature.empty()) throw pluss::Error("Name the calculated column");
    const auto features = frame.features();
    if (std::find(features.begin(), features.end(), step.feature) != features.end())
      throw pluss::Error("Calculated column name already exists");
    const auto result = evaluate_formula(step.value, frame);
    if (const auto* values = std::get_if<pluss::table::Shelf>(&result)) {
      if (values->size() != frame.ncases()) throw pluss::Error("Formula column length does not match the table");
      return frame.assign(step.feature, *values);
    }
    if (const auto* number = std::get_if<double>(&result))
      return frame.assign(step.feature, pluss::table::Shelf(pluss::series::full(
          {frame.ncases()}, *number, pluss::ScalarType::Float64)));
    if (!std::holds_alternative<std::string>(result))
      throw pluss::Error("A calculated column must return one value or column");
    return frame.assign(step.feature, pluss::table::Shelf(pluss::note::full(
        {frame.ncases()}, std::get<std::string>(result))));
  }
  // Preserve the existing project format. Older commands use the same
  // validation and execution handlers as the generated operation forms.
  switch (step.kind) {
    case StepKind::Sort:
      return operations::apply(frame, "sort", {step.feature, step.ascending ? "Ascending" : "Descending",
                                               step.nulls_last ? "Last" : "First"});
    case StepKind::Duplicates:
      return operations::apply(frame, "duplicates", {});
    case StepKind::DropNull:
      return operations::apply(frame, "drop_null", {step.feature});
    case StepKind::FillNull:
      return operations::apply(frame, "fill_null", {step.feature, step.value});
    case StepKind::Calculate:
      if (step.columns.size() != 1) throw pluss::Error("Enter a name for the calculated column");
      return operations::apply(frame, "calculate", {step.feature, step.columns.front(), step.relation, step.value});
    case StepKind::Summarize:
      if (step.relation == "count") return operations::apply(frame, "group_count", {step.value, step.feature});
      return operations::apply(frame, "group_summary", {step.value, step.feature, step.relation});
    case StepKind::Filter: {
      if (std::find(frame.features().begin(), frame.features().end(), step.feature) == frame.features().end())
        throw pluss::Error("Unknown column: " + step.feature);
      const auto column = frame.features(step.feature);
      if (step.relation == "date_range") return operations::date_filter(frame, step.feature, step.value);
      if (step.relation == "text_in") return operations::list_filter(frame, step.feature, step.value);
      if (step.relation == "range") return operations::range_filter(frame, step.feature, step.value);
      if (step.relation == "text_eq") return frame.filter(column.eq(step.value));
      if (step.relation == "text_ne") return frame.filter(column.ne(step.value));
      if (step.relation == "number_eq") return frame.filter(column.eq(numeric(step.value)));
      if (step.relation == "number_ne") return frame.filter(column.ne(numeric(step.value)));
      if (step.relation == "gt") return frame.filter(column.gt(numeric(step.value)));
      if (step.relation == "ge") return frame.filter(column.ge(numeric(step.value)));
      if (step.relation == "lt") return frame.filter(column.lt(numeric(step.value)));
      if (step.relation == "le") return frame.filter(column.le(numeric(step.value)));
      throw pluss::Error("Unknown filter operation");
    }
    case StepKind::Operation:
    case StepKind::Columns:
    case StepKind::FormulaColumn:
    case StepKind::FormulaMeasure:
    case StepKind::FormulaTable:
    case StepKind::Combine:
      break;
  }
  throw pluss::Error("Unknown project step kind");
}

// Replay against a copy-on-write Nexus. Each transformation sees the
// previous step's table, while the imported tables remain available for undo.
// A step that appends the rows of another table of the project.
pluss::table::DataFrame append_step_rows(const pluss::table::DataFrame& frame, const pluss::table::DataFrame& other, const ProjectStep& step) {
  const auto names = frame.features();
  for (const auto& name : names)
    if (std::find(other.features().begin(), other.features().end(), name) == other.features().end())
      throw pluss::Error(step.feature + " has no column " + name + ", so its rows cannot be appended");
  return frame.append(other.features(names));
}

// The statistic a card or a divisor takes of a column: count, mean, median, min, max, else the sum.
double aggregate_of(const pluss::Series& values, std::string_view aggregate) {
  // A cell that is not a number (a missing target, an infinity) takes no part: a sum or a mean reads the cells that are.
  if (aggregate == "count") return static_cast<double>(values.numel());
  const auto present = values.isfinite();
  if (!present.all().item<bool>()) {
    const auto kept = values.where(present, 0.0);
    const double found = present.to(pluss::ScalarType::Float64).sum().item<double>();
    if (aggregate == "mean") return found > 0 ? kept.sum().item<double>() / found : std::numeric_limits<double>::quiet_NaN();
    if (aggregate == "sum") return kept.sum().item<double>();
  }
  return (aggregate == "mean" ? values.mean() : aggregate == "median" ? values.median()
        : aggregate == "min" ? values.min() : aggregate == "max" ? values.max() : values.sum()).item<double>();
}

// The table a setting names when it is written table.column and the table is another table of the project.
std::string foreign_table(std::string_view name, const std::string& own, const std::vector<std::string>& tables) {
  const auto dot = name.find('.');
  if (dot == std::string_view::npos) return {};
  const std::string table(name.substr(0, dot));
  return table != own && std::find(tables.begin(), tables.end(), table) != tables.end() ? table : std::string();
}

// The columns a formula reads from linked tables: each [table.column] whose table is another table of the project.
std::map<std::string, std::vector<std::string>> linked_references(std::string_view expression, std::string_view key, const std::vector<std::string>& tables) {
  std::map<std::string, std::vector<std::string>> wanted;
  for (std::size_t at = expression.find('['); at != std::string_view::npos; at = expression.find('[', at + 1)) {
    const auto close = expression.find(']', at);
    if (close == std::string_view::npos) break;
    const auto name = expression.substr(at + 1, close - at - 1);
    const auto dot = name.find('.');
    if (dot == std::string_view::npos) continue;
    const std::string table(name.substr(0, dot)), column(name.substr(dot + 1));
    if (table == key || std::find(tables.begin(), tables.end(), table) == tables.end()) continue;
    auto& list = wanted[table];
    if (std::find(list.begin(), list.end(), column) == list.end()) list.push_back(column);
  }
  return wanted;
}

using LinkFn = std::function<pluss::table::DataFrame(const pluss::table::DataFrame&, const std::string&, const std::map<std::string, std::vector<std::string>>&)>;

pluss::bundle::Nexus replay(pluss::bundle::Nexus tables, std::string_view key,
                             std::span<const ProjectStep> steps, const LinkFn& link) {
  for (const auto& step : steps) {
    if (step.kind == StepKind::FormulaMeasure) continue;
    if (step.kind == StepKind::FormulaColumn) {
      // A formula may read columns of linked tables as [table.column]; they are joined on for the formula and dropped after it.
      const auto wanted = linked_references(step.value, key, tables.names());
      if (!wanted.empty()) {
        const auto before = tables.frame(std::string(key)).features();
        tables.apply_(key, [&](const auto& frame) {
          auto kept = before;
          kept.push_back(step.feature);
          return apply_step(link(frame, std::string(key), wanted), step).features(kept);
        });
        continue;
      }
    }
    if (step.kind == StepKind::Combine) {
      const auto names = tables.names();
      if (std::find(names.begin(), names.end(), step.feature) == names.end()) throw pluss::Error("Table " + step.feature + " is not in this project");
      if (step.feature == key) throw pluss::Error("A table cannot be combined with itself");
      const auto other = tables.frame(step.feature);
      tables.apply_(key, [&](const auto& frame) { return append_step_rows(frame, other, step); });
      continue;
    }
    tables.apply_(key, [&](const auto& frame) { return apply_step(frame, step); });
  }
  return tables;
}

} // namespace

Project::Project(fs::path file, bool recover, std::set<fs::path> approved)
    : file_(fs::absolute(std::move(file)).lexically_normal()), recovering_(recover), approved_(std::move(approved)),
      portable_(file_.extension() == ".pbi"),
      nexus_(std::vector<std::pair<std::string, pluss::table::DataFrame>>{}) {
  if (recover || fs::exists(file_)) load();
  recovering_ = false;
  edited_ = recover;   // what was recovered has not been saved
}

fs::path Project::assets() const {
  if (portable_) return fs::temp_directory_path();
  const auto dir = fs::path(file_.string() + ".assets") / EditorPolicy::asset_directory;
  if (fs::is_symlink(dir.parent_path()) || fs::is_symlink(dir))
    throw pluss::Error("Linked project asset directory");
  return dir;
}

fs::path Project::checked_source(std::string_view name, const fs::path& relative) const {
  if (portable_ || relative.empty() || relative.string().find('\0') != std::string::npos)
    throw pluss::Error("Invalid project source");
  auto path = fs::weakly_canonical(file_.parent_path() / relative);
  const auto ext = path.extension();
  if (ext != ".csv" && ext != ".parquet") throw pluss::Error("Unsupported project source");
  const auto dir = assets();
  const bool managed = path.parent_path() == fs::weakly_canonical(dir) && path.stem() == name;
  if (!managed && !approved_.contains(path)) throw SourceApproval{path};
  storage::check_size(path, ext == ".csv" ? EditorPolicy::import_ceiling() : EditorPolicy::max_extract_bytes());
  return path;
}

void Project::stash_active() {
  if (table_name_.empty()) return;
  tables_[table_name_] = {source_, steps_, undo_, redo_, next_id_, preview_id_,
                          table_format_, column_formats_};
}

void Project::activate(std::string_view name) {
  const auto it = tables_.find(std::string(name));
  if (it == tables_.end()) throw pluss::Error("Table is not in this workspace");
  table_name_ = it->first;
  source_ = it->second.source;
  steps_ = it->second.steps;
  undo_ = it->second.undo;
  redo_ = it->second.redo;
  next_id_ = it->second.next_id;
  preview_id_ = it->second.preview_id;
  table_format_ = it->second.table_format;
  column_formats_ = it->second.column_formats;
  reset_view();
}

void Project::select_table(std::string_view name) {
  if (name == table_name_) return;
  if (!tables_.contains(std::string(name))) throw pluss::Error("Table is not in this workspace");
  stash_active();
  activate(name);
}

void Project::retitle_table(std::string name, std::string title) {
  if (!tables_.contains(name)) throw pluss::Error("Table is not in this workspace");
  const auto first = title.find_first_not_of(" \t");
  title = first == std::string::npos ? std::string() : title.substr(first, title.find_last_not_of(" \t") - first + 1);
  if (title.size() > EditorPolicy::max_heading_length)
    throw pluss::Error("A title takes at most " + std::to_string(EditorPolicy::max_heading_length) + " characters");
  for (const unsigned char ch : title)
    if (ch < 0x20 || ch == 0x7f) throw pluss::Error("A title cannot hold line breaks or control characters");
  if (title.empty() || title == name) titles_.erase(name);
  else titles_[name] = std::move(title);
}

void Project::remove_table(std::string name) {
  stash_active();
  if (!tables_.contains(name)) throw pluss::Error("Table is not in this workspace");
  if (tables_.size() == 1) throw pluss::Error("The workspace keeps at least one table");
  for (const auto& page : pages_)
    if (page.table == name) throw pluss::Error("Page " + page.name + " shows " + name + ". Remove the page first");
  for (const auto& [owner, workspace] : tables_)
    for (const auto& step : workspace.steps)
      if (step.kind == StepKind::Combine && step.feature == name && owner != name)
        throw pluss::Error("A step of " + owner + " appends " + name + ". Remove that step first");
  const auto source = tables_.at(name).source;
  std::erase_if(relations_, [&](const Relation& link) { return link.left == name || link.right == name; });
  titles_.erase(name);
  origins_.erase(name);
  unique_cache_.clear();
  audit_cache_.clear();
  nexus_ = nexus_.drop({std::string_view(name)});
  const bool active = name == table_name_;
  tables_.erase(name);
  reset_view();
  if (active) {
    table_name_.clear();
    activate(tables_.begin()->first);
  }
  reset_view();
  // The stored copy goes too, when it is the one this project made for the table.
  if (!portable_ && !source.empty() && source.parent_path() == assets() && source.stem() == name) {
    std::error_code ignored;
    fs::remove(source, ignored);
  }
}

Project::WebFile Project::fetch_web(std::string_view address, std::size_t limit) {
  const std::string url(address);
  constexpr std::string_view scheme = "https://";
  if (url.rfind(scheme, 0) != 0) throw pluss::Error("Use an https address");
  const auto end = url.find_first_of("/?#", scheme.size());
  const auto authority = url.substr(scheme.size(), end == std::string::npos ? std::string::npos : end - scheme.size());
  if (authority.empty() || authority.find('@') != std::string::npos) throw pluss::Error("The address has no host, or has a user name in it");
  auto host = authority.substr(0, authority.rfind(':') == std::string::npos || authority.front() == '[' ? std::string::npos : authority.rfind(':'));
  for (auto& c : host) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  const auto starts = [&](std::string_view p) { return host.rfind(p, 0) == 0; };
  const bool local = host == "localhost" || host.ends_with(".localhost") || host.ends_with(".local") || host.ends_with(".internal") || host.front() == '[' ||
                     host.find('.') == std::string::npos || starts("127.") || starts("10.") || starts("192.168.") || starts("169.254.") || starts("0.") ||
                     (starts("172.") && host.size() > 6 && std::stoi(host.substr(4, 2)) >= 16 && std::stoi(host.substr(4, 2)) <= 31);
  if (local) throw pluss::Error("An address on this computer or its network cannot be used here");
  auto path = url.substr(0, url.find_first_of("?#", scheme.size()));
  const auto leaf = path.substr(path.rfind('/') + 1);
  if (leaf.empty() || EditorPolicy::import_kind(leaf) == EditorPolicy::ImportKind::Unknown)
    throw pluss::Error(std::string("The address must end in the name of ") + std::string(EditorPolicy::import_choices));
  const auto source = pluss::loader::detail::resolve_local_or_http_source(url, "PlussBI");
  const fs::path local_path = source.local_path();
  if (fs::file_size(local_path) > limit) throw pluss::Error(EditorPolicy::size_message(leaf, limit));
  std::ifstream in(local_path, std::ios::binary);
  WebFile file{leaf, std::string(fs::file_size(local_path), '\0')};
  if (!in.read(file.bytes.data(), static_cast<std::streamsize>(file.bytes.size()))) throw pluss::Error("Cannot read the downloaded file");
  return file;
}

Project::WebFile Project::unpack(std::string name, std::string bytes, std::size_t limit) {
  if (!pluss::loader::is_gzip(bytes)) return {std::move(name), std::move(bytes)};
  auto plain = pluss::loader::gunzip(bytes, limit);
  return {std::string(EditorPolicy::without_compression(name)), std::move(plain)};
}

std::string Project::sql_tables_json(std::string_view dump) {
  std::string out = "{\"tables\":[";
  for (const auto& table : pluss::loader::sql_dump_tables(dump)) {
    if (out.back() != '[') out += ',';
    out += "{\"name\":" + json_string(table.name) + ",\"rows\":" + std::to_string(table.rows) +
           ",\"columns\":" + std::to_string(table.columns.size()) + '}';
  }
  return out + "]}";
}

void Project::import_sql(std::string_view dump, std::string_view table, const CsvImport& options) {
  // One reader turns the table into CSV text; the CSV import then does what it does for any file: types, options, storage.
  // A dump marks a missing value as NULL, which the CSV text holds as an empty cell; any other text, such as NA, is a value.
  auto read = options;
  read.usual_missing = false;
  import_csv(std::string(table) + ".csv", pluss::loader::sql_dump_csv(dump, table), read);
}

namespace {
// The text of a file as UTF-8. A file that is not valid UTF-8 is read as Windows-1252, the usual encoding of such files.
std::string utf8_text(std::string_view bytes) {
  const auto valid = [&] {
    for (std::size_t i = 0; i < bytes.size();) {
      const auto c = static_cast<unsigned char>(bytes[i]);
      const std::size_t more = c < 0x80 ? 0 : (c >> 5) == 0x6 && c >= 0xC2 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E && c <= 0xF4 ? 3 : static_cast<std::size_t>(-1);
      if (more == static_cast<std::size_t>(-1) || i + more >= bytes.size() + (more == 0 ? 1 : 0)) return false;
      for (std::size_t k = 1; k <= more; ++k) if ((static_cast<unsigned char>(bytes[i + k]) & 0xC0) != 0x80) return false;
      i += more + 1;
    }
    return true;
  }();
  if (valid) return std::string(bytes);
  static constexpr char32_t high[32] = {0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
                                        0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};
  std::string out;
  out.reserve(bytes.size() + bytes.size() / 8);
  for (const char raw : bytes) {
    const auto c = static_cast<unsigned char>(raw);
    char32_t point = c;
    if (c >= 0x80 && c < 0xA0) point = high[c - 0x80];
    if (point < 0x80) out += static_cast<char>(point);
    else if (point < 0x800) { out += static_cast<char>(0xC0 | (point >> 6)); out += static_cast<char>(0x80 | (point & 0x3F)); }
    else { out += static_cast<char>(0xE0 | (point >> 12)); out += static_cast<char>(0x80 | ((point >> 6) & 0x3F)); out += static_cast<char>(0x80 | (point & 0x3F)); }
  }
  return out;
}
} // namespace

namespace {
// Writes the stored copy of a table into a staging folder and checks its size; the caller moves it into place.
fs::path write_stored(const pluss::table::DataFrame& frame, const fs::path& folder, const std::string& name) {
  const auto pending = folder / (name + ".pending" + EditorPolicy::stored_extension);
  frame.save_parquet(pending.string());
  storage::check_size(pending, EditorPolicy::max_extract_bytes());
  return pending;
}
}  // namespace

namespace {
// Reads a CSV file the way the options say (the rows, the separators, the missing values).
pluss::table::DataFrame read_csv_options(const fs::path& pending, const Project::CsvImport& options) {
  if (options.rows && *options.rows == 0) throw pluss::Error("Rows to read must be at least 1");
  if (options.delimiter && std::string(",;\t|").find(options.delimiter) == std::string::npos) throw pluss::Error("Choose a comma, semicolon, tab or bar as the delimiter");
  if (options.decimal != '.' && options.decimal != ',') throw pluss::Error("Choose a point or a comma as the decimal mark");
  if (options.thousands && options.thousands == options.decimal) throw pluss::Error("The thousands separator and the decimal mark must differ");
  pluss::loader::ReadCsvOptions read;
  read.ncases = options.rows;
  if (options.delimiter) { read.delimiter = options.delimiter; read.auto_detect_sep = false; }
  read.decimal = options.decimal;
  if (options.thousands) read.thousands = options.thousands;
  if (options.comment) read.comment = options.comment;
  read.na_values.insert(options.missing.begin(), options.missing.end());
  read.keep_default_na = options.usual_missing;
  read.dayfirst = options.day_first;
  read.header = options.header;
  if (!options.detect) {   // every column is read as the text it is written as, so codes such as 007 keep their zeros
    auto probe = read;
    probe.ncases = 1;
    for (const auto& name : pluss::table::DataFrame::load_csv(pending.string(), probe).features()) read.dtype[name] = "text";
  }
  return pluss::table::DataFrame::load_csv(pending.string(), read);
}
}  // namespace

void Project::import_csv(std::string_view filename, std::string_view bytes, const CsvImport& options) {
  if (bytes.empty()) throw pluss::Error("Choose a nonempty CSV file");
  if (bytes.size() > EditorPolicy::import_ceiling())
    throw pluss::Error(EditorPolicy::size_message("CSV", EditorPolicy::import_ceiling()));
  const std::string safe_name = fs::path(filename).filename().string();
  if (safe_name.empty() || fs::path(safe_name).extension() != ".csv")
    throw pluss::Error("Choose a .csv file");

  const std::string name = fs::path(safe_name).stem().string();
  if (!valid_table_name(name)) throw pluss::Error("CSV name may contain letters, numbers, _ or -");
  if (tables_.contains(name)) throw pluss::Error("A table named " + name + " is already in this workspace");
  if (tables_.size() >= EditorPolicy::max_tables)
    throw pluss::Error("Workspace has reached its table limit");
  const auto assets = this->assets();
  fs::create_directories(assets);
  storage::Scratch staging(assets);
  const fs::path path = assets / (name + ".csv");
  const fs::path pending = staging.root / (name + ".pending.csv");
  {
    std::ofstream out(pending, std::ios::binary | std::ios::trunc);
    if (!out) throw pluss::Error("Cannot write imported CSV");
    const auto text = utf8_text(bytes);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!out) throw pluss::Error("Cannot write imported CSV");
  }
  if (!options.plain()) {
    // A table read with options is stored as read, so reopening the project shows the same table.
    adopt_table(name, read_csv_options(pending, options));
    return;
  }
  auto frame = pluss::table::DataFrame::load_csv(pending.string());
  // The file is read once; the project keeps the table as it was read, so reopening shows the same columns.
  const auto stored = assets / (name + EditorPolicy::stored_extension);
  const auto kept = write_stored(frame, staging.root, name);
  auto next_nexus = nexus_.inject(name, frame);
  if (!portable_) fs::rename(kept, stored);
  stash_active();
  source_ = portable_ ? stored.filename() : stored;
  table_name_ = name;
  steps_.clear();
  undo_.clear();
  clear_redo();
  next_id_ = 1;
  preview_id_ = 0;
  table_format_ = {};
  column_formats_.clear();
  nexus_ = std::move(next_nexus);
  reset_view();
  stash_active();
  reset_view();
}

void Project::remember_origin(const std::string& table, std::string location, const CsvImport& options) {
  if (!tables_.contains(table) && table != table_name_) throw pluss::Error("Table is not in this workspace");
  if (location.empty()) { origins_.erase(table); return; }
  origins_[table] = Origin{std::move(location), options};
}

std::string Project::origin_of(const std::string& table) const {
  const auto found = origins_.find(table);
  return found == origins_.end() ? std::string() : found->second.location;
}

Project::WebFile Project::read_location(const std::string& location, std::size_t limit) {
  if (location.starts_with("https://")) {
    auto file = fetch_web(location, limit);
    return unpack(std::move(file.name), std::move(file.bytes), limit);
  }
  const fs::path path = location;
  if (!path.is_absolute() || !fs::is_regular_file(path)) throw pluss::Error("Cannot read " + location + "; the file is not there any more");
  if (fs::file_size(path) > limit) throw pluss::Error(EditorPolicy::size_message(path.filename().string(), limit));
  std::ifstream in(path, std::ios::binary);
  std::string bytes(fs::file_size(path), '\0');
  if (!in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) throw pluss::Error("Cannot read " + path.filename().string());
  return unpack(path.filename().string(), std::move(bytes), limit);
}

std::vector<Project::Refreshed> Project::refresh(const std::vector<std::string>& wanted) {
  if (!tables_.empty() || !table_name_.empty()) stash_active();
  std::vector<std::string> names = wanted;
  if (names.empty()) for (const auto& [name, origin] : origins_) names.push_back(name);
  if (names.empty()) throw pluss::Error("No table remembers a file to read again. Add a table from a file path or a web address first");
  for (const auto& name : names) {
    if (!tables_.contains(name)) throw pluss::Error("Table " + name + " is not in this workspace");
    if (!origins_.contains(name)) throw pluss::Error("Table " + name + " was not added from a file path or a web address, so there is nothing to read again");
  }
  const auto assets = this->assets();
  if (!portable_) fs::create_directories(assets);
  storage::Scratch staging(portable_ ? file_.parent_path() : assets);
  std::vector<std::pair<std::string, pluss::table::DataFrame>> fresh;
  for (const auto& name : names) {
    const auto& origin = origins_.at(name);
    WebFile file;
    try { file = read_location(origin.location, EditorPolicy::import_limit(std::nullopt)); }
    catch (const std::exception& error) { throw pluss::Error("Table " + name + ": " + error.what() + ". Nothing was changed"); }
    if (file.bytes.empty()) throw pluss::Error("The file of " + name + " is empty now; nothing was changed");
    const auto pending = staging.root / (name + ".reading.csv");
    {
      std::ofstream out(pending, std::ios::binary | std::ios::trunc);
      const auto text = utf8_text(file.bytes);
      out.write(text.data(), static_cast<std::streamsize>(text.size()));
      if (!out) throw pluss::Error("Cannot write the new rows of " + name);
    }
    try {
      fresh.emplace_back(name, origin.options.plain() ? pluss::table::DataFrame::load_csv(pending.string()) : read_csv_options(pending, origin.options));
    } catch (const std::exception& error) { throw pluss::Error("The file of " + name + " cannot be read now (" + error.what() + "); nothing was changed"); }
    fs::remove(pending);
  }
  // Try the new rows first: every step of each table must still run, and every relation must still find its keys.
  const auto before = nexus_;
  std::vector<Refreshed> report;
  try {
    for (const auto& [name, frame] : fresh) {
      report.push_back({name, static_cast<std::size_t>(nexus_.frame(name).ncases()), static_cast<std::size_t>(frame.ncases())});
      nexus_ = nexus_.drop({std::string_view(name)}).inject(name, frame);
      reset_view();
    }
    reset_view();
    for (const auto& [name, frame] : fresh) (void)replay(nexus_, name, tables_.at(name).steps, linker());
    for (const auto& link : relations_) {
      for (const auto& [table, key] : {std::pair{link.left, link.left_key}, std::pair{link.right, link.right_key}}) {
        const auto& have = nexus_.frame(table).features();
        if (std::find(have.begin(), have.end(), key) == have.end()) throw pluss::Error("the link between " + link.left + " and " + link.right + " needs the column " + key + " of " + table);
      }
    }
  } catch (const std::exception& error) {
    nexus_ = before;
    reset_view();
    throw pluss::Error(std::string("The new rows would break this project (") + error.what() + "); nothing was changed");
  }
  for (const auto& [name, frame] : fresh) {
    const auto& source = tables_.at(name).source;
    if (!portable_ && !source.empty() && source.parent_path() == assets && source.stem() == name) fs::rename(write_stored(frame, staging.root, name), source);
  }
  unique_cache_.clear();
  audit_cache_.clear();
  reset_view();
  return report;
}

namespace {
// An uploaded workbook lives only as long as one call: it is staged, read, and removed with its scratch folder.
pluss::loader::Workbook read_workbook(const fs::path& scratch, std::string_view bytes, pluss::loader::ReadExcelOptions options) {
  const fs::path book = scratch / "workbook.xlsx";
  {
    std::ofstream out(book, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw pluss::Error("Cannot write imported workbook");
  }
  return pluss::loader::load_excel_workbook(book.string(), options);
}
}  // namespace

std::string Project::excel_sheets_json(std::string_view bytes) {
  if (bytes.empty()) throw pluss::Error("Choose a nonempty Excel file");
  if (bytes.size() > EditorPolicy::import_ceiling()) throw pluss::Error(EditorPolicy::size_message("Workbook", EditorPolicy::import_ceiling()));
  const fs::path scratch = fs::temp_directory_path() / ("plussbi_sheets_" + std::to_string(std::hash<std::string_view>{}(bytes)));
  fs::create_directories(scratch);
  struct Remove { fs::path path; ~Remove() { std::error_code ignored; fs::remove_all(path, ignored); } } cleanup{scratch};
  pluss::loader::ReadExcelOptions options;
  options.all_sheets = true;
  std::string out = "{\"sheets\":[";
  for (const auto& [name, frame] : read_workbook(scratch, bytes, options)) {
    if (out.back() != '[') out += ',';
    out += "{\"name\":" + json_string(name) + ",\"rows\":" + std::to_string(frame.ncases()) +
           ",\"columns\":" + std::to_string(frame.nfeatures()) + '}';
  }
  return out + "]}";
}

void Project::import_excel(std::string_view filename, std::string_view bytes, const ExcelImport& choice) {
  if (bytes.empty()) throw pluss::Error("Choose a nonempty Excel file");
  if (bytes.size() > EditorPolicy::import_ceiling())
    throw pluss::Error(EditorPolicy::size_message("Workbook", EditorPolicy::import_ceiling()));
  const std::string safe_name = fs::path(filename).filename().string();
  if (fs::path(safe_name).extension() != ".xlsx") throw pluss::Error("Choose a .xlsx file");
  if (choice.header && choice.header_row < 1) throw pluss::Error("The header row starts at 1");
  const std::string stem = fs::path(safe_name).stem().string();
  const auto assets = this->assets();
  fs::create_directories(assets);
  storage::Scratch staging(assets);
  pluss::loader::ReadExcelOptions options;
  options.header = choice.header;
  options.header_row = choice.header_row - 1;
  options.auto_table_block = choice.find_table;
  options.read_dates = choice.dates;
  options.all_sheets = choice.sheets.empty();
  options.sheet_names = choice.sheets;
  auto sheets = read_workbook(staging.root, bytes, options);
  if (sheets.empty()) throw pluss::Error("The workbook has no sheets");
  if (tables_.size() + sheets.size() > EditorPolicy::max_tables)
    throw pluss::Error("Workspace has reached its table limit");
  std::vector<std::string> names;
  for (const auto& [sheet, frame] : sheets) {
    std::string label = sheets.size() == 1 ? stem : stem + "_" + sheet;
    for (auto& c : label)
      if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-') c = '_';
    if (!valid_table_name(label) || tables_.contains(label) || std::count(names.begin(), names.end(), label))
      throw pluss::Error("A table named " + label + " cannot be added to this workspace");
    names.push_back(std::move(label));
  }
  for (std::size_t i = 0; i < sheets.size(); ++i) {
    auto& frame = sheets[i].second;
    if (!choice.detect)
      for (const auto& column : frame.features())
        if (frame.features(column).kind() != pluss::table::ShelfKind::Note) frame = frame.assign(column, frame.features(column).cast().note());
    if (choice.rows) {
      if (*choice.rows == 0) throw pluss::Error("Rows to read must be at least 1");
      if (*choice.rows < static_cast<std::size_t>(frame.ncases())) frame = frame.head(static_cast<std::int64_t>(*choice.rows));
    }
    adopt_table(names[i], std::move(frame));
  }
}

pluss::bundle::Nexus Project::evaluated_tables(std::string_view name) const {
  if (name == table_name_) return view().tables;
  const auto it = tables_.find(std::string(name));
  if (it == tables_.end()) throw pluss::Error("Table is not in this workspace");
  // While one page is being drawn its plots share the table's steps: they are replayed once.
  if (drawing_) {
    if (const auto kept = replayed_.find(std::string(name)); kept != replayed_.end()) return kept->second;
    return replayed_.emplace(std::string(name), replay(nexus_, name, it->second.steps, linker())).first->second;
  }
  return replay(nexus_, name, it->second.steps, linker());
}

bool Project::reads_apart(const ReportPage& page, const Visual& visual) const {
  const auto owner = foreign_table(visual.measure, page.table, tables_names());
  if (owner.empty()) return false;
  std::set<std::string> seen{page.table};
  std::vector<std::string> queue{page.table};
  for (std::size_t at = 0; at < queue.size(); ++at)
    for (const auto& relation : relations_)
      if (relation.left == queue[at] && seen.insert(relation.right).second) queue.push_back(relation.right);
  return !seen.contains(owner);
}

// The columns of the tables linked to this one, as table.column, for the plot pickers.
std::string Project::linked_columns_json(std::string_view table) const {
  std::string text = "[", numeric = "[", apart = "[", apart_text = "[";
  // Tables one follows from many to one keep the rows of this table as they are; the tables that link to it, or to one it links to, can
  // only be read as a statistic of their own rows (a card's value or divisor), so their columns are listed apart.
  const auto reach = [&](bool forward_only) {
    std::set<std::string> seen{std::string(table)};
    std::vector<std::string> queue{std::string(table)}, reachable;
    for (std::size_t at = 0; at < queue.size(); ++at)
      for (const auto& relation : relations_) {
        const bool forward = relation.left == queue[at], backward = relation.right == queue[at];
        const std::string& next = forward ? relation.right : (backward && !forward_only) ? relation.left : std::string();
        if (next.empty() || !tables_.contains(next) || !seen.insert(next).second) continue;
        queue.push_back(next);
        reachable.push_back(next);
      }
    return reachable;
  };
  const auto kept = reach(true);
  // A plot can also draw the rows of any other table of the project (its columns are written table.column), so every one is listed.
  auto every = reach(false);
  for (const auto& [name, workspace] : tables_)
    if (name != table && std::find(every.begin(), every.end(), name) == every.end()) every.push_back(name);
  const auto list_of = [&](const std::vector<std::string>& tables_list, bool only_apart) {
    for (const auto& other : tables_list) {
      if (only_apart && std::find(kept.begin(), kept.end(), other) != kept.end()) continue;
      // A column another table gets from a step (a joined name, a date part) links like a loaded one, so the steps are replayed.
      const auto steps = tables_.at(other).steps.size();
      const auto replayed = steps ? std::optional<pluss::table::DataFrame>(evaluate_table(other)) : std::nullopt;
      const auto& frame = replayed ? *replayed : nexus_.frame(other);
      for (const auto& column : frame.features()) {
        const auto kind = frame.features(column).kind();
        if (kind != pluss::table::ShelfKind::Note && kind != pluss::table::ShelfKind::Series) continue;
        auto& list = only_apart ? (kind == pluss::table::ShelfKind::Note ? apart_text : apart) : kind == pluss::table::ShelfKind::Note ? text : numeric;
        list += (list.size() > 1 ? "," : "") + json_string(other + "." + column);
      }
    }
  };
  list_of(kept, false);
  list_of(every, true);
  return "\"linkedText\":" + text + "],\"linkedNumeric\":" + numeric + "],\"linkedApart\":" + apart + "],\"linkedApartText\":" + apart_text + "]";
}

pluss::table::DataFrame Project::evaluate_table(std::string_view name) const {
  return evaluated_tables(name).frame(name);
}

std::string Project::inspect_join_json(std::string_view right, const KeyPairs& keys) const {
  if (!has_source() || right == table_name_ || !tables_.contains(std::string(right)))
    throw pluss::Error("Choose another workspace table");
  if (keys.empty()) throw pluss::Error("Choose a key from each table");
  for (const auto& [left, other] : keys) if (left.empty() || other.empty()) throw pluss::Error("Choose a key from each table");
  auto left_frame = evaluate();
  auto right_frame = evaluate_table(right);
  align_key_types(left_frame, right_frame, keys);
  const auto audit = audit_keys(left_frame, right_frame, table_name_, std::string(right), keys);
  return "{\"left\":" + json_string(table_name_) +
         ",\"right\":" + json_string(right) +
         ",\"cardinality\":" + json_string(audit.cardinality()) +
         ",\"leftRows\":" + std::to_string(left_frame.ncases()) +
         ",\"rightRows\":" + std::to_string(right_frame.ncases()) +
         ",\"leftOrphans\":" + std::to_string(audit.left_orphans) +
         ",\"rightOrphans\":" + std::to_string(audit.right_orphans) +
         ",\"leftMissingKeys\":" + std::to_string(audit.left_missing) +
         ",\"rightMissingKeys\":" + std::to_string(audit.right_missing) + '}';
}

void Project::relate(std::string left, std::string left_key, std::string right, std::string right_key) {
  if (left == right) throw pluss::Error("Choose two different tables to relate");
  if (!tables_.contains(left) || !tables_.contains(right)) throw pluss::Error("Choose tables that are in this workspace");
  if (left_key.empty() || right_key.empty()) throw pluss::Error("Choose a column in each table");
  const auto& left_frame = nexus_.frame(left);
  const auto& right_frame = nexus_.frame(right);
  const auto has = [](const pluss::table::DataFrame& frame, const std::string& column) {
    const auto& names = frame.features();
    return std::find(names.begin(), names.end(), column) != names.end();
  };
  if (!has(left_frame, left_key)) throw pluss::Error("Unknown column: " + left + "." + left_key);
  if (!has(right_frame, right_key)) throw pluss::Error("Unknown column: " + right + "." + right_key);
  if (left_frame.features(left_key).ptype() != right_frame.features(right_key).ptype())
    throw pluss::Error("Related columns must hold the same kind of values");
  for (const auto& known : relations_)
    if ((known.left == left && known.left_key == left_key && known.right == right && known.right_key == right_key) ||
        (known.left == right && known.left_key == right_key && known.right == left && known.right_key == left_key))
      throw pluss::Error("These columns are already related");
  if (relations_.size() >= EditorPolicy::max_relations) throw pluss::Error("Workspace has reached its relation limit");
  relations_.push_back({std::move(left), std::move(left_key), std::move(right), std::move(right_key)});
}

void Project::unrelate(std::size_t index) {
  if (index >= relations_.size()) throw pluss::Error("Choose a relation to remove");
  relations_.erase(relations_.begin() + static_cast<std::ptrdiff_t>(index));
}

std::string Project::relations_brief_json() const {
  std::string json = "[";
  for (const auto& relation : relations_) {
    if (json.size() > 1) json += ',';
    json += "{\"left\":" + json_string(relation.left) + ",\"leftKey\":" + json_string(relation.left_key) +
            ",\"right\":" + json_string(relation.right) + ",\"rightKey\":" + json_string(relation.right_key) + '}';
  }
  return json + ']';
}

// The Relations view: every table with its columns, each relation audited, and the links the data suggests. A column
// name shared by two tables suggests a link when one side holds each value once (the side the other points to).
// The audit of one link, as the JSON fields it is shown in (counted once, then kept until the data changes).
const std::string& Project::relation_audit_fields(const Relation& relation) const {
  const auto id = relation.left + '\x1f' + relation.left_key + '\x1f' + relation.right + '\x1f' + relation.right_key;
  auto cached = audit_cache_.find(id);
  if (cached == audit_cache_.end()) {
    const auto audit = audit_keys(nexus_.frame(relation.left), nexus_.frame(relation.right), relation.left, relation.right,
                                  {{relation.left_key, relation.right_key}});
    cached = audit_cache_.emplace(id,
        ",\"cardinality\":" + json_string(audit.cardinality()) +
        ",\"leftOrphans\":" + std::to_string(audit.left_orphans) +
        ",\"rightOrphans\":" + std::to_string(audit.right_orphans)).first;
  }
  return cached->second;
}

std::string Project::relation_audit_json(std::size_t index) const {
  if (index >= relations_.size()) throw pluss::Error("There is no link number " + std::to_string(index) + ".");
  return "{\"index\":" + std::to_string(index) + relation_audit_fields(relations_[index]) + '}';
}

std::string Project::relations_json(bool counted) const {
  std::string tables = "[";
  std::map<std::string, std::vector<std::pair<std::string, std::string>>> shared;  // column -> (table, kind)
  for (const auto& [name, workspace] : tables_) {
    const auto& frame = nexus_.frame(name);
    if (tables.size() > 1) tables += ',';
    const auto title = titles_.find(name);
    tables += "{\"name\":" + json_string(name) + ",\"rows\":" + std::to_string(frame.ncases()) +
              ",\"title\":" + json_string(title == titles_.end() ? std::string() : title->second) + ",\"columns\":[";
    bool first = true;
    for (const auto& column : frame.features()) {
      const auto kind = frame.features(column).ptype();
      tables += std::string(first ? "" : ",") + "{\"name\":" + json_string(column) + ",\"kind\":" + json_string(kind) + '}';
      first = false;
      shared[column].emplace_back(name, kind);
    }
    tables += "]}";
  }
  tables += ']';
  std::string linked = "[";
  for (const auto& relation : relations_) {
    if (linked.size() > 1) linked += ',';
    linked += "{\"left\":" + json_string(relation.left) + ",\"leftKey\":" + json_string(relation.left_key) +
              ",\"right\":" + json_string(relation.right) + ",\"rightKey\":" + json_string(relation.right_key);
    if (counted) linked += relation_audit_fields(relation);
    else linked += ",\"pending\":true";
    linked += '}';
  }
  linked += ']';
  const auto unique = [&](const std::string& table, const std::string& column) {
    const auto key = std::make_pair(table, column);
    const auto found = unique_cache_.find(key);
    if (found != unique_cache_.end()) return found->second;
    return unique_cache_.emplace(key, nexus_.validate_keys(table, {column})).first->second;
  };
  const auto related = [&](const std::string& a, const std::string& ak, const std::string& b, const std::string& bk) {
    for (const auto& known : relations_)
      if ((known.left == a && known.left_key == ak && known.right == b && known.right_key == bk) ||
          (known.left == b && known.left_key == bk && known.right == a && known.right_key == ak)) return true;
    return false;
  };
  std::string suggested = "[";
  const bool suggesting = counted;   // finding keys that hold each value once reads whole columns
  const auto ends_with = [](const std::string& text, std::string_view tail) {
    return text.size() >= tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
  };
  for (const auto& [column, holders] : shared) {
    if (!suggesting) break;
    // A column named after a table (account_id in account) is that table's own key, and the other tables point at it.
    std::string owner;
    for (const auto& holder : holders) if (column == holder.first + std::string(EditorPolicy::relation_owner_suffix)) owner = holder.first;
    const bool key_like = !owner.empty() || column == EditorPolicy::relation_key_name ||
        std::any_of(EditorPolicy::relation_key_suffixes.begin(), EditorPolicy::relation_key_suffixes.end(),
                    [&](std::string_view tail) { return ends_with(column, tail); });
    if (!key_like) continue;
    for (std::size_t i = 0; i < holders.size(); ++i)
      for (std::size_t j = i + 1; j < holders.size(); ++j) {
        if (holders[i].second != holders[j].second) continue;
        const std::string* from = &holders[i].first;
        const std::string* to = &holders[j].first;
        if (!owner.empty()) {
          if (*from != owner && *to != owner) continue;
          if (*from == owner) std::swap(from, to);
          if (!unique(*to, column)) continue;
        } else {
          const bool from_unique = unique(*from, column), to_unique = unique(*to, column);
          if (!from_unique && !to_unique) continue;
          if (from_unique && !to_unique) std::swap(from, to);   // the many side points at the one side
        }
        if (related(*from, column, *to, column)) continue;
        if (suggested.size() > 1) suggested += ',';
        suggested += "{\"left\":" + json_string(*from) + ",\"leftKey\":" + json_string(column) +
                     ",\"right\":" + json_string(*to) + ",\"rightKey\":" + json_string(column) +
                     ",\"cardinality\":" + json_string(std::string(unique(*from, column) ? "one" : "many") + "-to-" +
                                                          (unique(*to, column) ? "one" : "many")) + '}';
      }
  }
  // Tables whose columns all carry a short prefix of the table (l_orderkey, o_orderkey) share the part after the prefix: the same
  // idea as a shared name, one key column in each table, the many side pointing at the one side.
  if (suggesting) {
    struct Holder { std::string table, column, kind; };
    std::map<std::string, std::vector<Holder>> stems;
    for (const auto& [name, workspace] : tables_) {
      const auto& frame = nexus_.frame(name);
      for (const auto& column : frame.features()) {
        const auto cut = column.find('_');
        if (cut == std::string::npos || cut == 0 || cut > EditorPolicy::relation_prefix_max || column.size() - cut - 1 < 3) continue;
        const auto stem = column.substr(cut + 1);
        if (!std::any_of(EditorPolicy::relation_stem_endings.begin(), EditorPolicy::relation_stem_endings.end(),
                         [&](std::string_view tail) { return ends_with(stem, tail); })) continue;
        stems[stem].push_back({name, column, frame.features(column).ptype()});
      }
    }
    for (const auto& [stem, holders] : stems)
      for (std::size_t i = 0; i < holders.size(); ++i)
        for (std::size_t j = i + 1; j < holders.size(); ++j) {
          const auto* from = &holders[i];
          const auto* to = &holders[j];
          if (from->table == to->table || from->column == to->column || from->kind != to->kind) continue;
          const bool from_unique = unique(from->table, from->column), to_unique = unique(to->table, to->column);
          if (!from_unique && !to_unique) continue;
          if (from_unique && !to_unique) std::swap(from, to);   // the many side points at the one side
          if (related(from->table, from->column, to->table, to->column)) continue;
          if (suggested.size() > 1) suggested += ',';
          suggested += "{\"left\":" + json_string(from->table) + ",\"leftKey\":" + json_string(from->column) +
                       ",\"right\":" + json_string(to->table) + ",\"rightKey\":" + json_string(to->column) +
                       ",\"cardinality\":" + json_string(std::string(unique(from->table, from->column) ? "one" : "many") + "-to-" +
                                                            (unique(to->table, to->column) ? "one" : "many")) + '}';
        }
  }
  suggested += ']';
  return "{\"tables\":" + tables + ",\"relations\":" + linked + ",\"suggestions\":" + suggested +
         ",\"counted\":" + (counted ? "true" : "false") + '}';
}

void Project::join_table(std::string name, std::string right, KeyPairs keys, std::string how) {
  if (!has_source() || !tables_.contains(right) || right == table_name_)
    throw pluss::Error("Choose two different workspace tables to join");
  if (!valid_table_name(name) || tables_.contains(name))
    throw pluss::Error("Choose a new table name using letters, numbers, _ or -");
  if (tables_.size() >= EditorPolicy::max_tables)
    throw pluss::Error("Workspace has reached its table limit");
  if (keys.empty()) throw pluss::Error("Choose a key from each table");
  for (const auto& [left, other] : keys) if (left.empty() || other.empty()) throw pluss::Error("Choose a key from each table");
  pluss::relational::JoinSpec spec;
  spec.keys = std::move(keys);
  spec.how = parse_join_mode(how);
  spec.right_suffix = EditorPolicy::joined_column_suffix;
  auto left_frame = evaluate();
  auto right_frame = evaluate_table(right);
  align_key_types(left_frame, right_frame, spec.keys);
  const pluss::bundle::Nexus current({{table_name_, std::move(left_frame)}, {right, std::move(right_frame)}});
  auto joined = current.join(table_name_, right, spec);
  adopt_table(std::move(name), std::move(joined));
}

void Project::keep_table(std::string name) {
  if (!has_source()) throw pluss::Error("Load a table first");
  if (!valid_table_name(name) || tables_.contains(name))
    throw pluss::Error("Choose a new table name using letters, numbers, _ or -");
  if (tables_.size() >= EditorPolicy::max_tables) throw pluss::Error("Workspace has reached its table limit");
  adopt_table(std::move(name), evaluate());
}

void Project::adopt_table(std::string name, pluss::table::DataFrame frame) {
  const auto assets = this->assets();
  fs::create_directories(assets);
  storage::Scratch staging(assets);
  const auto path = assets / (name + EditorPolicy::stored_extension);
  const auto pending = write_stored(frame, staging.root, name);
  auto next_nexus = nexus_.inject(name, frame);
  if (!portable_) fs::rename(pending, path);
  stash_active();
  source_ = portable_ ? path.filename() : path;
  table_name_ = std::move(name);
  steps_.clear();
  undo_.clear();
  clear_redo();
  next_id_ = 1;
  preview_id_ = 0;
  table_format_ = {};
  column_formats_.clear();
  nexus_ = std::move(next_nexus);
  reset_view();
  stash_active();
  reset_view();
}


const Project::EvaluatedView& Project::view(std::uint64_t through_id) const {
  if (!has_source()) throw pluss::Error("Import a CSV first");
  if (cached_view_ && cached_through_id_ == through_id) return *cached_view_;
  std::span<const ProjectStep> steps(steps_);
  if (through_id) {
    const auto end = std::find_if(steps.begin(), steps.end(),
        [through_id](const auto& step) { return step.id == through_id; });
    if (end == steps.end()) throw pluss::Error("Project step no longer exists");
    steps = steps.first(std::distance(steps.begin(), end) + 1);
  }
  EvaluatedView result{replay(nexus_, table_name_, steps, linker()), {}};
  // Measures see the complete selected view, including later filters.
  for (const auto& step : steps) {
    if (step.kind != StepKind::FormulaMeasure) continue;
    result.measures.emplace(step.id, result.tables.evaluate(table_name_, [&](const auto& frame) {
      return evaluate_measure(step.value, frame);
    }));
  }
  cached_view_ = std::move(result);
  cached_through_id_ = through_id;
  return *cached_view_;
}

pluss::table::DataFrame Project::evaluate(std::uint64_t through_id) const {
  return view(through_id).tables.frame(table_name_);
}

void Project::remember(const std::vector<ProjectStep>& before) {
  if (undo_.size() >= EditorPolicy::max_history) undo_.erase(undo_.begin());
  undo_.push_back(before);
}

void Project::append_step(ProjectStep step) {
  if (steps_.size() >= EditorPolicy::max_steps)
    throw pluss::Error("This project has reached the " + std::to_string(EditorPolicy::max_steps) + " step limit");
  const auto before = steps_;
  step.id = next_id_;
  steps_.push_back(std::move(step));
  reset_view();
  try { (void)evaluate(); }
  catch (...) { steps_.pop_back(); reset_view(); throw; }
  remember(before);
  clear_redo();
  ++next_id_;
  preview_id_ = 0;
}

void Project::filter(std::string feature, std::string relation, std::string value) {
  if (feature.empty() || value.empty()) throw pluss::Error("Choose a column and value");
  append_step({0, StepKind::Filter, std::move(feature), std::move(relation), std::move(value)});
}

void Project::sort(std::string feature, bool ascending, bool nulls_last) {
  if (feature.empty()) throw pluss::Error("Choose a column to sort");
  append_step({0, StepKind::Sort, std::move(feature), {}, {}, ascending, nulls_last});
}

void Project::select_columns(std::vector<std::string> columns) {
  if (columns.empty()) throw pluss::Error("Select at least one column");
  if (std::any_of(columns.begin(), columns.end(), [](const auto& name) { return name.empty(); }))
    throw pluss::Error("Column names cannot be empty");
  auto unique = columns;
  std::sort(unique.begin(), unique.end());
  if (std::adjacent_find(unique.begin(), unique.end()) != unique.end())
    throw pluss::Error("Select each column only once");
  append_step({0, StepKind::Columns, {}, {}, {}, true, true, std::move(columns)});
}

void Project::fill_null(std::string feature, std::string value) {
  if (feature.empty() || value.empty()) throw pluss::Error("Choose a column and replacement value");
  append_step({0, StepKind::FillNull, std::move(feature), {}, std::move(value)});
}

void Project::drop_null(std::string feature) {
  if (feature.empty()) throw pluss::Error("Choose a column to check for nulls");
  append_step({0, StepKind::DropNull, std::move(feature)});
}

void Project::drop_duplicates() {
  append_step({0, StepKind::Duplicates});
}

void Project::operation(std::string id, std::vector<std::string> args) {
  append_step({0, StepKind::Operation, {}, std::move(id), {}, true, true, std::move(args)});
}

void Project::calculate(std::string name, std::string source, std::string operation, std::string amount) {
  if (name.empty() || source.empty() || amount.empty())
    throw pluss::Error("Choose a source, a new column name, and a number");
  append_step({0, StepKind::Calculate, std::move(source), std::move(operation),
               std::move(amount), true, true, {std::move(name)}});
}

void Project::summarize(std::string group, std::string measure, std::string statistic) {
  if (group.empty() || measure.empty()) throw pluss::Error("Choose group and measure columns");
  append_step({0, StepKind::Summarize, std::move(measure), std::move(statistic), std::move(group)});
}

void Project::formula_column(std::string name, std::string expression) {
  if (name.empty()) throw pluss::Error("Name the calculated column");
  append_step({0, StepKind::FormulaColumn, std::move(name), {}, std::move(expression)});
}

void Project::formula_measure(std::string name, std::string expression) {
  if (name.empty()) throw pluss::Error("Name the measure");
  if (std::any_of(steps_.begin(), steps_.end(), [&](const auto& step) {
        return step.kind == StepKind::FormulaMeasure && step.feature == name;
      })) throw pluss::Error("Measure name already exists");
  append_step({0, StepKind::FormulaMeasure, std::move(name), {}, std::move(expression)});
}

void Project::append_table(std::string other) {
  if (!has_source()) throw pluss::Error("Load a table first");
  if (other.empty()) throw pluss::Error("Choose a table to append");
  append_step({0, StepKind::Combine, std::move(other), "append", {}});
}

void Project::formula_table(std::string expression) {
  append_step({0, StepKind::FormulaTable, {}, {}, std::move(expression)});
}

void Project::set_number_format(std::string scope, std::string column, NumberFormat format) {
  if (!has_source()) throw pluss::Error("Import a CSV before formatting numbers");
  if (scope == "table") {
    validate_number_format(format);
    table_format_ = std::move(format);
  } else if (scope == "column") {
    const auto names = evaluate().features();
    if (std::find(names.begin(), names.end(), column) == names.end())
      throw pluss::Error("Choose an existing column to format");
    if (evaluate().features(column).kind() != pluss::table::ShelfKind::Series)
      throw pluss::Error("Number formatting applies to numeric Series columns");
    validate_number_format(format);
    column_formats_[std::move(column)] = std::move(format);
  } else if (scope == "inherit") {
    column_formats_.erase(column);
  } else throw pluss::Error("Choose table or column number formatting");
  stash_active();
}

// Match a bounded sample with the same formula evaluator used for full replay.
// Only the chosen expression is saved. Examples never become table data.
std::string Project::formula_examples_json(const std::string& source, const std::string& other,
                                           const std::vector<std::string>& examples) const {
  return view().tables.evaluate(table_name_, [&](const auto& frame) {
    using Kind = pluss::table::ShelfKind;
    const auto count = std::min(frame.ncases(), EditorPolicy::example_rows);
    if (!count) throw pluss::Error("Examples need at least one row");
    const auto sample = frame.features(other.empty() ? std::vector<std::string>{source}
        : std::vector<std::string>{source, other}).slice(0, count);
    const auto column = sample.features(source);
    const auto ref = "[" + json_string(source) + "]";
    std::vector<std::string> candidates;
    if (!other.empty()) {
      if (column.kind() != Kind::Series || sample.features(other).kind() != Kind::Series)
        throw pluss::Error("Choose two numeric columns");
      for (const auto op : {" + ", " - ", " * ", " / "})
        candidates.push_back(ref + op + "[" + json_string(other) + "]");
    } else if (column.kind() == Kind::Note) {
      for (const auto fn : {"UPPER", "LOWER", "PROPER", "TRIM", "LTRIM", "RTRIM", "LEN"})
        candidates.push_back(fn + ("(" + ref + ")"));
    } else if (column.kind() == Kind::Series) {
      for (const auto fn : {"ABS", "ROUND", "CUMSUM"})
        candidates.push_back(fn + ("(" + ref + ")"));
    } else throw pluss::Error("Choose a text or numeric column");
    const auto cell = [](const auto& values, auto row) {
      return pluss::table::detail::valid_at(values, row) ? display_value(values, row) : std::string{};
    };
    std::string json = "{\"rows\":[";
    for (std::int64_t i = 0; i < count; ++i) {
      if (i) json += ',';
      json += "[" + json_string(cell(column, i));
      if (!other.empty()) json += "," + json_string(cell(sample.features(other), i));
      json += "]";
    }
    json += "],\"matches\":[";
    if (std::any_of(examples.begin(), examples.end(), [](const auto& v) { return !v.empty(); })) {
      if (examples.size() != static_cast<std::size_t>(count)) throw pluss::Error("Refresh the example rows");
      bool first = true;
      for (const auto& expression : candidates) {
        try {
          const auto values = std::get<pluss::table::Shelf>(evaluate_formula(expression, sample));
          bool match = true;
          for (std::int64_t i = 0; i < count; ++i) {
            if (examples[i].empty()) continue;
            const auto actual = cell(values, i);
            if (examples[i] == actual) continue;
            if (values.kind() == Kind::Series && !actual.empty() &&
                operations::numeric(examples[i]) == operations::numeric(actual)) continue;
            match = false;
            break;
          }
          if (!match) continue;
          if (!first) json += ',';
          first = false;
          json += json_string(expression);
        } catch (const pluss::Error&) { continue; }
      }
    }
    return json + "]}";
  });
}

std::string Project::formula_preview_json(std::string_view expression, bool measure) const {
  const auto result = view().tables.evaluate(table_name_, [&](const auto& frame) {
    return measure ? FormulaValue(evaluate_measure(expression, frame)) : evaluate_formula(expression, frame);
  });
  if (const auto* values = std::get_if<pluss::table::Shelf>(&result))
    return "{\"shape\":\"column\",\"kind\":" + json_string(values->ptype()) +
           ",\"rows\":" + std::to_string(values->size()) + '}';
  if (const auto* table = std::get_if<pluss::table::DataFrame>(&result))
    return "{\"shape\":\"table\",\"rows\":" + std::to_string(table->ncases()) +
           ",\"columns\":" + std::to_string(table->nfeatures()) + '}';
  if (const auto* number = std::get_if<double>(&result))
    return "{\"shape\":\"scalar\",\"value\":" + json_string(std::to_string(*number)) + '}';
  if (std::holds_alternative<std::monostate>(result))
    return "{\"shape\":\"none\"}";
  return "{\"shape\":\"scalar\",\"value\":" + json_string(std::get<std::string>(result)) + '}';
}

void Project::edit_filter(std::uint64_t id, std::string feature, std::string relation, std::string value) {
  if (feature.empty() || value.empty()) throw pluss::Error("Choose a column and value");
  const auto found = std::find_if(steps_.begin(), steps_.end(), [id](const auto& step) { return step.id == id; });
  if (found == steps_.end() || found->kind != StepKind::Filter) throw pluss::Error("Filter step no longer exists");
  const auto before = steps_;
  *found = {id, StepKind::Filter, std::move(feature), std::move(relation), std::move(value)};
  reset_view();
  try { (void)evaluate(); }
  catch (...) { steps_ = before; reset_view(); throw; }
  remember(before);
  clear_redo();
  preview_id_ = 0;
}

void Project::move_step(std::uint64_t id, std::size_t to) {
  const auto found = std::find_if(steps_.begin(), steps_.end(), [id](const auto& step) { return step.id == id; });
  if (found == steps_.end()) throw pluss::Error("Project step no longer exists");
  if (to >= steps_.size()) throw pluss::Error("Invalid step position");
  const auto before = steps_;
  const auto from = static_cast<std::size_t>(found - steps_.begin());
  auto moved = std::move(*found);
  steps_.erase(found);
  steps_.insert(steps_.begin() + static_cast<std::ptrdiff_t>(to), std::move(moved));
  if (from == to) return;
  reset_view();
  try { (void)evaluate(); }
  catch (...) { steps_ = before; reset_view(); throw; }
  remember(before);
  clear_redo();
  preview_id_ = 0;
}

void Project::set_page_defaults(std::size_t index, std::string_view settings) {
  auto& page = pages_.at(index);
  if (page.locked) throw pluss::Error("Unlock the page first");
  const auto json = JsonReader(settings).parse();
  if (!json) throw pluss::Error("Invalid page defaults");
  page.defaults = charts::validate_defaults(*json);
}

void Project::remove_step(std::uint64_t id) {
  const auto found = std::find_if(steps_.begin(), steps_.end(), [id](const auto& step) { return step.id == id; });
  if (found == steps_.end()) throw pluss::Error("Project step no longer exists");
  const auto before = steps_;
  steps_.erase(found);
  reset_view();
  try { (void)evaluate(); }
  catch (...) { steps_ = before; reset_view(); throw; }
  remember(before);
  clear_redo();
  preview_id_ = 0;
}

void Project::preview_step(std::uint64_t id) {
  (void)evaluate(id);
  preview_id_ = id;
}

std::string Project::report_state() const { return pages_json(); }

void Project::note_report(const std::string& before) {
  if (before == report_state()) return;
  if (report_undo_.size() >= EditorPolicy::max_history) report_undo_.erase(report_undo_.begin());
  report_undo_.push_back({before, undo_.size()});
  clear_redo();
}

namespace {
// The state a report history entry names, read back the way a saved project is: the canvas is the one the editor draws now.
std::optional<Json> report_from(const std::string& state) {
  return JsonReader("{\"report\":" + state + "}").parse();
}
}  // namespace

void Project::undo() {
  if (!report_undo_.empty() && report_undo_.back().data == undo_.size()) {
    auto change = std::move(report_undo_.back());
    report_undo_.pop_back();
    report_redo_.push_back({report_state(), undo_.size()});
    const auto root = report_from(change.state);
    read_report(*root, false, EditorPolicy::canvas_columns);
    reset_view();
    return;
  }
  if (undo_.empty()) return;
  redo_.push_back(steps_);
  steps_ = std::move(undo_.back());
  undo_.pop_back();
  reset_view();
  preview_id_ = 0;
}

void Project::redo() {
  if (!report_redo_.empty() && report_redo_.back().data == undo_.size()) {
    auto change = std::move(report_redo_.back());
    report_redo_.pop_back();
    report_undo_.push_back({report_state(), undo_.size()});
    const auto root = report_from(change.state);
    read_report(*root, false, EditorPolicy::canvas_columns);
    reset_view();
    return;
  }
  if (redo_.empty()) return;
  remember(steps_);
  steps_ = std::move(redo_.back());
  redo_.pop_back();
  reset_view();
  preview_id_ = 0;
}

std::string Project::preview_html() const {
  if (!has_source()) return "<p class=\"empty\">Import a CSV to start exploring your data.</p>";
  const auto frame = evaluate(preview_id_);
  return std::string("<p class=\"count\">") +
      (preview_id_ ? "Preview after selected step · " : "Final view · ") +
      std::to_string(frame.ncases()) + " rows · " +
      std::to_string(frame.nfeatures()) + " columns</p>" +
      "<div class=\"data-grid\" role=\"region\" aria-label=\"Data grid\" tabindex=\"0\"></div>";
}

std::string Project::grid_json(std::int64_t start, std::int64_t count) const {
  if (start < 0 || count < 1 || count > EditorPolicy::max_window_rows)
    throw pluss::Error("Invalid grid window");
  const auto frame = evaluate(preview_id_);
  if (start > frame.ncases()) throw pluss::Error("Grid window starts past the last row");
  const auto row_count = std::min(count, frame.ncases() - start);
  const auto column_count = std::min(frame.nfeatures(), EditorPolicy::preview_columns);
  std::vector<std::int64_t> indices(static_cast<std::size_t>(row_count));
  for (std::int64_t row = 0; row < row_count; ++row)
    indices[static_cast<std::size_t>(row)] = start + row;
  std::vector<pluss::table::Shelf> columns;
  columns.reserve(static_cast<std::size_t>(column_count));
  std::string result = "{\"start\":" + std::to_string(start) +
      ",\"totalRows\":" + std::to_string(frame.ncases()) +
      ",\"totalColumns\":" + std::to_string(frame.nfeatures()) +
      ",\"columns\":[";
  for (std::int64_t column = 0; column < column_count; ++column) {
    const auto& name = frame.features()[static_cast<std::size_t>(column)];
    auto values = frame.features(name);
    if (column) result += ',';
    const bool numeric = values.kind() == pluss::table::ShelfKind::Series ||
                         values.kind() == pluss::table::ShelfKind::Duration;
    result += "{\"name\":" + json_string(name) + ",\"kind\":" +
              json_string(values.ptype()) + ",\"numeric\":" +
              (numeric ? "true" : "false") + '}';
    // Dates are shown as dates; the numbers behind them are an engine detail.
    columns.push_back(cell_column(values.take(indices)));
  }
  result += "],\"rows\":[";
  for (std::int64_t row = 0; row < row_count; ++row) {
    if (row) result += ',';
    result += '[';
    for (std::int64_t column = 0; column < column_count; ++column) {
      if (column) result += ',';
      const auto& values = columns[static_cast<std::size_t>(column)];
      if (!pluss::table::detail::valid_at(values, row)) {
        result += "null";
      } else {
        result += json_string(shown_value(values, row, effective_format(table_format_, column_formats_,
            frame.features()[static_cast<std::size_t>(column)])));
      }
    }
    result += ']';
  }
  return result + "]}";
}

std::string Project::grid_column_width_json(std::int64_t column) const {
  const auto frame = evaluate(preview_id_);
  if (column < 0 || column >= std::min(frame.nfeatures(), EditorPolicy::preview_columns))
    throw pluss::Error("Column is outside the data grid");
  const auto& name = frame.features()[static_cast<std::size_t>(column)];
  const auto values = cell_column(frame.features(name));
  std::string longest = name;
  for (std::int64_t row = 0; row < values.size(); ++row) {
    if (!pluss::table::detail::valid_at(values, row)) continue;
    auto text = display_value(values, row);
    if (text.size() > longest.size()) longest = std::move(text);
  }
  return "{\"column\":" + std::to_string(column) + ",\"longest\":" + json_string(longest) + '}';
}

std::string Project::selection_json(std::vector<std::pair<std::int64_t, std::int64_t>> cells) const {
  if (cells.size() > EditorPolicy::max_selection_cells)
    throw pluss::Error("Selection exceeds the editor cell limit");
  const auto frame = evaluate(preview_id_);
  std::sort(cells.begin(), cells.end());
  cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
  std::map<std::int64_t, std::vector<std::int64_t>> rows_by_column;
  for (const auto& [row, column] : cells) {
    if (row < 0 || row >= frame.ncases() || column < 0 ||
        column >= std::min(frame.nfeatures(), EditorPolicy::preview_columns))
      throw pluss::Error("Selection contains a cell outside the data grid");
    rows_by_column[column].push_back(row);
  }
  std::int64_t filled = 0;
  std::int64_t numeric_count = 0;
  double sum = 0.0;
  for (const auto& [column, indices] : rows_by_column) {
    const auto& name = frame.features()[static_cast<std::size_t>(column)];
    const auto values = frame.features(name).take(indices);
    filled += values.size() - values.nnull();
    if (values.kind() == pluss::table::ShelfKind::Series) {
      const auto finite = values.dropinvalid();
      if (finite.size()) {
        numeric_count += finite.size();
        sum += finite.sum().to_dbl();
      }
    }
  }
  return "{\"selected\":" + std::to_string(cells.size()) +
         ",\"filled\":" + std::to_string(filled) +
         ",\"numericCount\":" + std::to_string(numeric_count) +
         ",\"sum\":" + std::to_string(sum) +
         ",\"average\":" + std::to_string(numeric_count ? sum / numeric_count : 0.0) + '}';
}

namespace {
using namespace picture;   // the plot drawing the browser's copy of the engine shares
void validate_page_name(const std::string& name) {
  if (name.find_first_not_of(" \t\r\n") == name.npos ||
      name.size() > EditorPolicy::page_name_bytes)
    throw pluss::Error("Enter a shorter, nonempty page name");
}

using charts::parse_colour;

// One declared field as the editor reads it; `shared` says whether a project or page default may set it.
std::string field_json(const charts::Field& field, bool shared) {
  std::string out = "{\"key\":" + json_string(field.key) + ",\"label\":" + json_string(field.label)
       + ",\"control\":" + json_string(field.control) + ",\"initial\":" + json_string(field.initial)
       + ",\"swatches\":" + pluss::bi::detail::json_object(field.swatches)
       + ",\"visibleIf\":" + json_string(field.visible_if) + ",\"mark\":" + json_string(field.mark)
       + ",\"shared\":" + (shared ? "true" : "false")
       + ",\"min\":" + std::to_string(field.min) + ",\"max\":" + std::to_string(field.max) + ",\"choices\":[";
  for (const auto& choice : field.choices) {
    if (out.back() != '[') out += ',';
    out += json_string(choice);
  }
  return out + "]}";
}

std::string chart_sections_json() {
  std::string out = "[";
  for (const auto& section : charts::sections()) {
    if (out.back() != '[') out += ',';
    out += "{\"id\":" + json_string(section.id) + ",\"title\":" + json_string(section.title)
         + ",\"parent\":" + json_string(section.parent) + ",\"applies\":" + json_string(charts::applies(section.requirement))
         + ",\"fields\":[";
    for (const auto& field : section.fields) {
      if (out.back() != '[') out += ',';
      out += field_json(field, !charts::visual_only().contains(field.key));
    }
    out += "]}";
  }
  return out + "]";
}

// The one Style panel of a section, a card and a pocket (Style.h), in the shape the chart form reads.
std::string style_sections_json() {
  std::string out = "[{\"id\":\"style\",\"title\":\"Style\",\"parent\":\"\",\"applies\":\"\",\"fields\":[";
  for (const auto& field : style::fields()) {
    if (out.back() != '[') out += ',';
    out += field_json(field, true);
  }
  return out + "]}]";
}

// Shared definitions for the Plot ribbon, saved bindings and Flash dispatch.

struct PlotFamily {
  std::string_view label, x_label, y_label, description;
  bool numeric_x, aggregate;
  bool single = false; // one numeric column, no category or X axis
  bool card = false;   // drawn as a card of text, not on axes
  bool animated = false; // drawn by the browser from a table of frames, not as one picture
  bool data = false;     // drawn by the browser as a table of text
  bool bindless = false; // takes no column bindings; its settings choose the columns
  std::string_view depth_label{}; // a third binding, when the family has one beyond the spatial plots
  bool depth_numeric = true;
  std::string_view ribbon{};      // the ribbon tab that holds this family's button; empty means Visuals
};
constexpr PlotFamily discrete{"Discrete", "Category", "Value", "Sum values by category.", false, true};
constexpr PlotFamily continuous{"Continuous", "X axis", "Y axis", "Plot numeric pairs from each row.", true, false};
constexpr PlotFamily bubble_family{"Continuous", "X axis", "Y axis", "Draw a disc for each row, its area following a third column.", true, false, false, false, false, false, false, "Size", true};
constexpr PlotFamily discrete3d{"Discrete", "Category", "Value", "Sum values by category.", false, true};
constexpr PlotFamily distribution{"Distribution", "Value", "Count", "Show how one numeric column is spread.", true, false, true};
constexpr PlotFamily kpi_family{"KPI", "Value", "Value", "Show one headline number.", true, false, true, true};
constexpr PlotFamily text_family{"Text", "Text", "Text", "Write words on the page.", true, false, true, true, false, false, true, {}, true, "Insert"};
constexpr PlotFamily picture_family{"Picture", "Picture", "Picture", "Place a picture or an animated image on the page.", true, false, true, true, false, false, true, {}, true, "Insert"};
constexpr PlotFamily citation_family{"Citation", "Source", "Source", "Name a source on the page.", true, false, true, true, false, false, true, {}, true, "Insert"};
constexpr PlotFamily bibliography_family{"Bibliography", "Sources", "Sources", "List every source cited in the project.", true, false, true, true, false, false, true, {}, true, "Insert"};
constexpr PlotFamily race_family{"Discrete", "Category", "Value", "Animate bars over a time column.", false, true, false, false, true, false, false, "Time", true};
constexpr PlotFamily table_family{"Table", "Column", "Value", "Show rows and columns of this page's table.", false, false, false, false, false, true, true};
constexpr PlotFamily choices_family{"Choices", "Parameters", "Parameters", "Show choice parameters as buttons to pick from.", false, false, false, false, false, true, true};
constexpr PlotFamily matrix_family{"Matrix", "Rows", "Value", "Cross two text columns and aggregate one number.", false, false, false, false, false, true, false, "Columns", false};
// Both breakdowns read the plot's column and then its levels (View > Interactions > Drill), and are drawn by the browser from the parts the engine sends.
constexpr PlotFamily tree_family{"Breakdown", "Break down by", "Value", "Open a number into its parts, level by level.", false, false, false, false, false, true};
constexpr PlotFamily influence_family{"Breakdown", "Explain by", "Number", "Rank the column values that move a number.", false, false, false, false, false, true};
constexpr PlotFamily heat_family{"Discrete", "Category", "Value", "Sum values by pair of categories.", false, true, false, false, false, false, false, "Rows", false};
constexpr PlotFamily stack_family{"Discrete", "Category", "Value", "Sum values by category, split into layers by a second category.", false, true, false, false, false, false, false, "Layers", false};
constexpr PlotFamily mixed{"Mixed", "Category", "Value", "Compare individual values across categories.", false, false};

enum class PlotOrder { Top, Source, ByX };
using CardDraw = std::string (*)(const pluss::Series&, const NumberFormat&, const charts::Settings&);
using RaceDraw = std::string (*)(const operations::Frame&, const std::string&, const std::string&, const std::string&);
using FormatOf = std::function<NumberFormat(const std::string&)>;
using DataDraw = std::string (*)(const operations::Frame&, const std::string&, const std::string&, const std::string&,
                                 const FormatOf&, const charts::Settings&);
// One race: the time steps in order, the categories, and each category's summed value at each step (null when it has
// none). The browser ranks and animates; the engine only sums. A race too large to play is refused, never cut.
std::string race_data(const operations::Frame& frame, const std::string& group, const std::string& measure,
                      const std::string& time) {
  if (time == group || time == measure) throw pluss::Error("Choose a time column different from the category and value");
  const auto sums = frame.group().by({group, time}).sum(measure);
  if (!sums.ncases()) throw pluss::Error("No rows available for this page");
  const auto& columns = sums.features();
  const auto labels = flash::detail::note_values(sums.features(columns[0]).as_note());
  const auto stamps = sums.features(columns[1]).as_series().items<double>();
  const auto amounts = sums.features(columns.back()).as_series().items<double>();
  std::map<double, std::size_t> step_of;
  std::map<std::string, std::size_t> name_of;
  std::vector<std::string> names;
  for (std::size_t row = 0; row < labels.size(); ++row) {
    step_of.emplace(stamps[row], 0);
    if (name_of.emplace(labels[row], names.size()).second) names.push_back(labels[row]);
  }
  if (step_of.size() > EditorPolicy::race_max_steps)
    throw pluss::Error("The animation has " + std::to_string(step_of.size()) + " time steps; filter the page to at most " +
                       std::to_string(EditorPolicy::race_max_steps));
  if (names.size() > EditorPolicy::race_max_names)
    throw pluss::Error("The animation has " + std::to_string(names.size()) + " categories; filter the page to at most " +
                       std::to_string(EditorPolicy::race_max_names));
  std::vector<double> times;
  for (auto& [stamp, index] : step_of) { index = times.size(); times.push_back(stamp); }
  const std::size_t width = names.size();
  std::vector<double> cells(times.size() * width, std::numeric_limits<double>::quiet_NaN());
  for (std::size_t row = 0; row < labels.size(); ++row)
    cells[step_of.at(stamps[row]) * width + name_of.at(labels[row])] = amounts[row];
  const auto number = [](double value) {
    if (!std::isfinite(value)) return std::string("null");
    std::ostringstream out;
    out << std::setprecision(15) << value;
    return out.str();
  };
  std::string json = "{\"times\":[";
  for (std::size_t step = 0; step < times.size(); ++step) json += (step ? "," : "") + number(times[step]);
  json += "],\"names\":[";
  for (std::size_t name = 0; name < width; ++name) json += (name ? "," : "") + json_string(names[name]);
  json += "],\"values\":[";
  for (std::size_t step = 0; step < times.size(); ++step) {
    json += step ? ",[" : "[";
    for (std::size_t name = 0; name < width; ++name) json += (name ? "," : "") + number(cells[step * width + name]);
    json += ']';
  }
  return json + "]}";
}

std::string setting(const charts::Settings& settings, const std::string& key, std::string fallback) {
  const auto at = settings.find(key);
  return at == settings.end() ? std::move(fallback) : at->second;
}

// A number typed into a setting, or the fallback when the setting is empty.
double number_setting(const charts::Settings& settings, const char* key, double fallback) {
  const auto text = setting(settings, key, {});
  if (text.empty()) return fallback;
  double value = 0;
  if (!parse_number(text, value)) throw pluss::Error("Write a number, or a parameter that holds one, for " + std::string(key));
  return value;
}

// A table's cells as JSON text: numbers in the column's own format, missing values as null.
// The rule of the Conditional formatting section as JSON, or "null" when no rule is set. A threshold must be a number.
std::string cell_rule_json(const charts::Settings& settings, const char* number = "") {
  const std::string suffix = number;
  const auto rule = setting(settings, ("cfRule" + suffix).c_str(), "none");
  if (rule == "none") return "null";
  const auto value = setting(settings, ("cfValue" + suffix).c_str(), "");
  const bool threshold = charts::rule_has_threshold(rule);
  if (threshold) {
    std::size_t used = 0;
    try { (void)std::stod(value, &used); } catch (const std::exception&) { used = 0; }
    if (value.empty() || used != value.size()) throw pluss::Error("Enter a number to compare with");
  }
  return "{\"rule\":" + json_string(rule) + ",\"value\":" + (threshold ? value : std::string("null")) +
         ",\"colour\":" + json_string(setting(settings, ("cfColour" + suffix).c_str(), "#2f7de1")) +
         ",\"column\":" + json_string(setting(settings, ("cfColumn" + suffix).c_str(), "")) +
         ",\"side\":" + json_string(setting(settings, "cfBarSide", "left")) + "}";
}

std::string cell_json(const pluss::table::Shelf& column, std::int64_t row, const NumberFormat& format) {
  if (!pluss::table::detail::valid_at(column, row)) return "null";
  return json_string(shown_value(column, row, format));
}

// A table that summarizes: one row for each value of the group column, a number column summed, a text column counted by
// its distinct values, and optionally the ratio of two number columns' totals.
// The columns a formula reads, as data[column], in the order it names them.
std::vector<std::string> formula_inputs(const std::string& expression) {
  std::vector<std::string> names;
  for (std::size_t at = 0; (at = expression.find("data[", at)) != std::string::npos;) {
    const auto end = expression.find(']', at);
    if (end == std::string::npos) break;
    auto name = expression.substr(at + 5, end - at - 5);
    if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(std::move(name));
    at = end;
  }
  return names;
}
// A statement line: a label and a formula over the totals of each group, as in `Gross margin % = data[gross_margin] / data[net_sales] : percent`.
struct StatementLine {
  std::string label, expression;
  bool percent = false;   // `: percent`, the value is a share and reads as a percent
  bool rate = false;      // `: rate`, the value is per unit, so the amount scale does not apply to it
  // The columns the formula reads, in the order it names them.
  std::vector<std::string> inputs() const { return formula_inputs(expression); }
};
std::vector<StatementLine> statement_lines(std::string_view text) {
  std::vector<StatementLine> lines;
  const auto trim = [](std::string value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return std::string();
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
  };
  for (std::size_t start = 0; start <= text.size();) {
    auto end = text.find('\n', start);
    if (end == std::string_view::npos) end = text.size();
    auto line = trim(std::string(text.substr(start, end - start)));
    start = end + 1;
    if (line.empty()) continue;
    const auto equals = line.find('=');
    if (equals == std::string::npos) throw pluss::Error("A statement line reads: label = formula");
    StatementLine parsed{trim(line.substr(0, equals)), trim(line.substr(equals + 1))};
    if (const auto colon = parsed.expression.rfind(':'); colon != std::string::npos) {
      const auto kind = trim(parsed.expression.substr(colon + 1));
      if (kind == "percent" || kind == "rate") {
        (kind == "percent" ? parsed.percent : parsed.rate) = true;
        parsed.expression = trim(parsed.expression.substr(0, colon));
      }
    }
    if (parsed.label.empty() || parsed.expression.empty()) throw pluss::Error("A statement line reads: label = formula");
    if (parsed.inputs().empty()) throw pluss::Error("The formula of " + parsed.label + " must read a column, as data[column]");
    // Only the totals, numbers and + - * / ( ): a shared file computes the same lines from the same totals.
    std::string rest = parsed.expression;
    for (auto at = rest.find("data["); at != std::string::npos; at = rest.find("data[")) rest.erase(at, rest.find(']', at) - at + 1);
    if (rest.find_first_not_of("0123456789.+-*/() \t") != std::string::npos)
      throw pluss::Error("The formula of " + parsed.label + " may use column totals, numbers and + - * / ( ) only");
    lines.push_back(std::move(parsed));
  }
  return lines;
}

// A calculated column: a formula over the totals of the columns it reads, worked out for each group. SUM(data[column]) is that total over every
// group, so `data[sales] / SUM(data[sales])` is each group's share of the whole.
struct TableRatio {
  std::string name, expression;
  bool percent = false;
  int decimals = -1;   // the page's choice for every calculated column; below zero keeps the editor's own count
  std::vector<std::string> inputs() const { return formula_inputs(expression); }
  // A formula that reads the total over every group is a part of that whole: the groups shown add up to their part of it.
  bool shares_whole() const { return expression.find("SUM(") != std::string::npos; }
  // The number format of the column: a percent, or a plain number.
  NumberFormat format() const {
    NumberFormat out;
    out.style = percent ? "percent" : "general";
    out.decimals = decimals >= 0 ? decimals : percent ? EditorPolicy::ratio_percent_decimals : EditorPolicy::ratio_decimals;
    return out;
  }
};
// The calculated columns, one `name = formula` per line, with `: percent` after a formula that is a share.
std::vector<TableRatio> calculated_columns(std::string_view text) {
  std::vector<TableRatio> columns;
  const auto trim = [](std::string value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return std::string();
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
  };
  for (std::size_t start = 0; start <= text.size();) {
    auto end = text.find('\n', start);
    if (end == std::string_view::npos) end = text.size();
    auto line = trim(std::string(text.substr(start, end - start)));
    start = end + 1;
    if (line.empty()) continue;
    const auto equals = line.find('=');
    if (equals == std::string::npos) throw pluss::Error("A calculated column reads: name = formula");
    TableRatio made;
    made.name = trim(line.substr(0, equals));
    made.expression = trim(line.substr(equals + 1));
    if (const auto colon = made.expression.rfind(':'); colon != std::string::npos && trim(made.expression.substr(colon + 1)) == "percent") {
      made.percent = true;
      made.expression = trim(made.expression.substr(0, colon));
    }
    if (made.name.empty() || made.expression.empty()) throw pluss::Error("A calculated column reads: name = formula");
    if (made.inputs().empty()) throw pluss::Error("The formula of " + made.name + " must read a column, as data[column]");
    // Column totals, SUM of one, numbers and + - * / ( ): a shared file works the same columns out from the same totals.
    std::string rest = made.expression;
    for (auto at = rest.find("data["); at != std::string::npos; at = rest.find("data[")) rest.erase(at, rest.find(']', at) - at + 1);
    for (auto at = rest.find("SUM"); at != std::string::npos; at = rest.find("SUM")) rest.erase(at, 3);
    if (rest.find_first_not_of("0123456789.+-*/() \t") != std::string::npos)
      throw pluss::Error("The formula of " + made.name + " may use column totals, SUM of a column total, numbers and + - * / ( ) only");
    columns.push_back(std::move(made));
  }
  return columns;
}
struct TableSummary {
  std::string group;
  std::vector<std::string> columns;
  std::vector<TableRatio> ratios;
  // A statement: each line is a row, and each value of the group is a column. The change columns compare the last two.
  std::vector<StatementLine> lines;
  bool change = false;
  // Show the period the page picks (else the latest) beside the one before it, with the change between them.
  bool previous = false;
  std::string benchmark;
  // Beside each ratio, its change since the earlier period of this column (the period the page picks, else the latest, against the one before it).
  bool delta = false;
  // Beside each value (a summed column or a ratio), its change as a percent of the earlier period's value.
  bool percent = false;
  std::string period;
  bool compares() const { return delta || percent; }
  std::vector<std::string> values() const {   // the summed columns and the ratios, as the table names them
    std::vector<std::string> names;
    for (const auto& name : columns) if (name != group) names.push_back(name);
    for (const auto& ratio : ratios) names.push_back(ratio.name);
    return names;
  }
  // One value alone has a column called "Chg %"; several are told apart by the value's name.
  std::string percent_name(const std::string& value) const { return values().size() == 1 ? "Chg %" : value + " Chg %"; }
  const std::string* percent_source(const std::string& name) const {
    if (!percent) return nullptr;
    static thread_local std::string found;
    for (const auto& value : values()) if (percent_name(value) == name) { found = value; return &found; }
    return nullptr;
  }
  int places = -1;   // the page's choice for every ratio; below zero keeps the editor's own count
  NumberFormat percent_format() const {
    NumberFormat out;
    out.style = "decimal";
    out.decimals = places >= 0 ? places : EditorPolicy::ratio_decimals;
    return out;
  }
  static std::string delta_name(const TableRatio& ratio) { return "\xCE\x94 " + ratio.name; }
  const TableRatio* delta_named(const std::string& name) const {
    for (const auto& ratio : ratios) if (delta && delta_name(ratio) == name) return &ratio;
    return nullptr;
  }
  bool statement() const { return !lines.empty(); }
  std::vector<std::string> inputs() const {
    std::vector<std::string> names;
    for (const auto& line : lines)
      for (auto& name : line.inputs()) if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(std::move(name));
    return names;
  }
  bool active() const { return !group.empty(); }
  bool has_ratio() const { return !ratios.empty(); }
  const TableRatio* ratio_named(const std::string& name) const {
    for (const auto& ratio : ratios) if (ratio.name == name) return &ratio;
    return nullptr;
  }
  std::vector<std::string> labels() const {   // the columns of the summary, in order
    std::vector<std::string> out{group};
    for (const auto& name : columns) if (name != group) out.push_back(name);
    for (const auto& ratio : ratios) out.push_back(ratio.name);
    if (delta) for (const auto& ratio : ratios) out.push_back(delta_name(ratio));
    if (percent) for (const auto& value : values()) out.push_back(percent_name(value));
    return out;
  }
};
// The names a table shows over its columns, one "column = name" per line. They change what a reader sees, never the column itself,
// so sorting, cell rules and the data keep using the column's own name.
std::map<std::string, std::string> column_labels(const charts::Settings& settings) {
  std::map<std::string, std::string> labels;
  const auto text = setting(settings, "tableLabels", "");
  const auto trim = [](std::string value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return std::string();
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
  };
  for (std::size_t start = 0; start <= text.size();) {
    auto end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    const auto line = text.substr(start, end - start);
    start = end + 1;
    if (trim(line).empty()) continue;
    const auto equals = line.find('=');
    if (equals == std::string::npos) throw pluss::Error("A column name reads: column = name");
    const auto column = trim(line.substr(0, equals)), name = trim(line.substr(equals + 1));
    if (column.empty() || name.empty()) throw pluss::Error("A column name reads: column = name");
    labels[column] = name;
  }
  return labels;
}
TableSummary table_summary(const charts::Settings& settings) {
  TableSummary spec;
  spec.group = setting(settings, "tableGroup", "");
  if (spec.group.empty()) return spec;
  const auto chosen = setting(settings, "tableColumns", "");
  if (!chosen.empty()) spec.columns = operations::split_list(chosen);
  spec.ratios = calculated_columns(setting(settings, "tableCalcs", ""));
  if (const auto places = setting(settings, "tableRatioPlaces", ""); !places.empty())
    for (auto& ratio : spec.ratios) ratio.decimals = std::stoi(places);
  spec.lines = statement_lines(setting(settings, "tableLines", ""));
  spec.change = setting(settings, "tableChange", "false") == "true";
  spec.previous = setting(settings, "tableCompare", "off") == "previous";
  spec.benchmark = setting(settings, "tableBenchmark", "Previous");
  spec.delta = setting(settings, "tableDelta", "false") == "true";
  spec.percent = setting(settings, "tablePercent", "false") == "true";
  if (const auto places = setting(settings, "tableRatioPlaces", ""); !places.empty()) spec.places = std::stoi(places);
  spec.period = setting(settings, "tablePeriod", "");
  if (spec.compares() && spec.period.empty()) throw pluss::Error("Choose the period column the changes are read from");
  if (spec.delta && !spec.has_ratio()) throw pluss::Error("A table shows the change of its ratios: add a ratio");
  if (spec.columns.empty() && !spec.has_ratio() && !spec.statement()) throw pluss::Error("Choose the columns to summarize");
  return spec;
}
// How a statement line reads: a share as a percent, a rate with plain decimals, anything else in the column's own format.
NumberFormat statement_format(const StatementLine& line, const NumberFormat& percent, NumberFormat plain) {
  if (line.percent) return percent;
  if (line.rate) {
    plain.scale = "none";
    plain.decimals = EditorPolicy::ratio_decimals;
    if (plain.style == "general") plain.style = "decimal";
  }
  return plain;
}
// The total of each named column for every value of the group, in the order summarize_table keeps its groups; the columns carry their own names.
operations::Frame group_sums(const operations::Frame& frame, const std::string& group, const std::vector<std::string>& names) {
  const auto& available = frame.features();
  for (const auto& name : names)
    if (std::find(available.begin(), available.end(), name) == available.end()) throw pluss::Error("Unknown column " + name);
  const auto amounts = [&](const std::string& name) {
    const auto sums = operations::apply(frame, "group_summary", {group, name, "sum"});
    return sums.features(sums.features().back()).as_series();
  };
  const auto first = operations::apply(frame, "group_summary", {group, names.front(), "sum"});
  auto sums = first.features({first.features().front()});
  for (const auto& name : names) sums = sums.assign(name, amounts(name));
  return sums;
}
// A calculated column's value for the rows as a whole: its formula on the totals of the columns it reads. A formula that is a part of the
// whole (it reads SUM) is, for the groups `listed`, the part of the whole they hold.
double calculated_total(const operations::Frame& rows, const std::string& group, const TableRatio& ratio, const std::set<std::string>* listed) {
  const auto sums = group_sums(rows, group, ratio.inputs());
  if (sums.ncases() == 0) return std::numeric_limits<double>::quiet_NaN();
  const auto first_value = [&](const operations::Frame& frame) {
    const auto value = evaluate_formula(ratio.expression, frame);
    const auto* column = std::get_if<pluss::table::Shelf>(&value);
    return column && column->size() == frame.ncases() ? column->as_series().items<double>() : std::vector<double>{};
  };
  if (listed && ratio.shares_whole()) {
    const auto keys = cell_column(sums.features(group));
    const auto each = first_value(sums);
    double part = 0.0;
    for (std::size_t i = 0; i < each.size(); ++i)
      if (pluss::table::detail::valid_at(keys, static_cast<std::int64_t>(i)) && listed->count(display_value(keys, static_cast<std::int64_t>(i), true))) part += each[i];
    return part;
  }
  // One row holding the total of each column (of the listed groups, when some are), so the formula reads the totals.
  const auto n = sums.ncases();
  std::vector<std::int64_t> rows_kept;
  const auto keys = cell_column(sums.features(group));
  for (std::int64_t i = 0; i < n; ++i)
    if (!listed || (pluss::table::detail::valid_at(keys, i) && listed->count(display_value(keys, i, true)))) rows_kept.push_back(i);
  if (rows_kept.empty()) return std::numeric_limits<double>::quiet_NaN();
  const auto chosen = sums.take(pluss::RangeView<std::int64_t>(rows_kept));
  auto one = chosen.slice(0, 1);
  for (const auto& name : ratio.inputs()) {
    const double total = chosen.features(name).as_series().sum().item<double>();
    one = one.assign(name, pluss::table::Shelf(pluss::series::full({1}, total, pluss::ScalarType::Float64)));
  }
  const auto value = first_value(one);
  return value.empty() ? std::numeric_limits<double>::quiet_NaN() : value.front();
}
// A formula over the totals of the columns it reads (a number card's value or benchmark), as SUM(data[sales]) / SUM(data[units]): each column is totalled over
// the rows, a missing cell taking no part, and the formula reads the one row of totals.
double formula_total(const operations::Frame& rows, const std::string& expression) {
  const auto names = formula_inputs(expression);
  if (names.empty()) throw pluss::Error("The formula must read a column, as SUM(data[column])");
  auto one = rows.slice(0, 1);
  for (const auto& name : names) {
    if (rows.features(name).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("The formula reads numeric columns: " + name + " is not one");
    one = one.assign(name, pluss::table::Shelf(pluss::series::full({1}, aggregate_of(rows.features(name).dropinvalid().as_series(), "sum"), pluss::ScalarType::Float64)));
  }
  const auto value = evaluate_formula(expression, one);
  if (const auto* number = std::get_if<double>(&value)) return *number;
  const auto* column = std::get_if<pluss::table::Shelf>(&value);
  if (!column || column->size() != 1) throw pluss::Error("The formula must give one number");
  return column->as_series().item<double>();
}
// The summary as a table of its own, one column for each label.
operations::Frame summarize_table(const operations::Frame& frame, const TableSummary& spec, const operations::Frame* earlier = nullptr) {
  const auto& available = frame.features();
  const auto known = [&](const std::string& name) {
    if (std::find(available.begin(), available.end(), name) == available.end()) throw pluss::Error("Unknown column " + name);
  };
  known(spec.group);
  const auto statistic = [&](const std::string& name) {
    known(name);
    return frame.features(name).kind() == pluss::table::ShelfKind::Series ? std::string("sum") : std::string("distinct");
  };
  const auto per_group = [&](const std::string& name) {
    return operations::apply(frame, "group_summary", {spec.group, name, statistic(name)});
  };
  const auto amounts = [](const operations::Frame& table) { return table.features(table.features().back()).as_series(); };
  const auto first = per_group(!spec.columns.empty() ? spec.columns.front() : spec.ratios.front().inputs().front());
  auto result = first.features({first.features().front()});   // the group column alone, one row for each group
  for (const auto& name : spec.columns)
    if (name != spec.group) result = result.assign(name, amounts(per_group(name)));
  for (const auto& ratio : spec.ratios) {
    const auto sums = group_sums(frame, spec.group, ratio.inputs());
    const auto value = evaluate_formula(ratio.expression, sums);
    const auto* column = std::get_if<pluss::table::Shelf>(&value);
    if (!column || column->size() != sums.ncases()) throw pluss::Error("The formula of " + ratio.name + " must give one number for each " + spec.group);
    result = result.assign(ratio.name, *column);
  }
  if (spec.percent) {   // each value's change as a percent of the earlier period's value, group by group; a group the earlier period lacks has none
    auto plain = spec;
    plain.delta = false;
    plain.percent = false;
    const auto before = earlier ? summarize_table(*earlier, plain) : result;
    const auto names = cell_column(before.features(spec.group));
    std::map<std::string, std::size_t> row_of;
    for (std::int64_t i = 0; i < before.ncases(); ++i)
      if (pluss::table::detail::valid_at(names, i)) row_of.emplace(display_value(names, i), static_cast<std::size_t>(i));
    const auto here = cell_column(result.features(spec.group));
    for (const auto& value : spec.values()) {
      const auto now = result.features(value).as_series().items<double>(), then = before.features(value).as_series().items<double>();
      std::vector<double> change(now.size(), 0.0);
      std::vector<std::uint8_t> known(now.size(), 0);
      for (std::size_t i = 0; i < now.size() && earlier; ++i) {
        if (!pluss::table::detail::valid_at(here, static_cast<std::int64_t>(i))) continue;
        const auto at = row_of.find(display_value(here, static_cast<std::int64_t>(i)));
        if (at == row_of.end() || then[at->second] == 0.0) continue;
        change[i] = (now[i] - then[at->second]) / std::abs(then[at->second]) * 100.0;
        known[i] = 1;
      }
      const auto size = static_cast<std::int64_t>(change.size());
      result = result.assign(spec.percent_name(value),
                             pluss::table::Shelf(pluss::make_series(change, {size}), pluss::make_series(known, {size}).to(pluss::ScalarType::Bool)));
    }
  }
  if (spec.delta) {   // each ratio less the same ratio of the earlier period, group by group; a group the earlier period lacks has none
    auto plain = spec;
    plain.delta = false;
    const auto before = earlier ? summarize_table(*earlier, plain) : result;
    const auto names = cell_column(before.features(spec.group));
    std::map<std::string, std::size_t> row_of;
    for (std::int64_t i = 0; i < before.ncases(); ++i)
      if (pluss::table::detail::valid_at(names, i)) row_of.emplace(display_value(names, i), static_cast<std::size_t>(i));
    const auto here = cell_column(result.features(spec.group));
    for (const auto& ratio : spec.ratios) {
      const auto now = result.features(ratio.name).as_series().items<double>(), then = before.features(ratio.name).as_series().items<double>();
      std::vector<double> change(now.size(), 0.0);
      std::vector<std::uint8_t> known(now.size(), 0);   // a group the earlier period lacks has no change: a missing cell, not a number
      for (std::size_t i = 0; i < now.size() && earlier; ++i) {
        if (!pluss::table::detail::valid_at(here, static_cast<std::int64_t>(i))) continue;
        if (const auto at = row_of.find(display_value(here, static_cast<std::int64_t>(i))); at != row_of.end()) {
          change[i] = now[i] - then[at->second];
          known[i] = 1;
        }
      }
      const auto size = static_cast<std::int64_t>(change.size());
      result = result.assign(TableSummary::delta_name(ratio),
                             pluss::table::Shelf(pluss::make_series(change, {size}), pluss::make_series(known, {size}).to(pluss::ScalarType::Bool)));
    }
  }
  return result;
}

// The rows of the latest period (up to the one the page picks) and of the one before it. A period is a number or a text; text periods sort by their characters.
struct PeriodRows {
  std::optional<operations::Frame> now, before;
};
PeriodRows period_rows(const operations::Frame& frame, const std::string& period, const std::string& chosen) {
  const auto at = frame.features(period);
  PeriodRows rows;
  const auto split = [&](const auto& all, const auto& limit) {
    std::vector<typename std::remove_cvref_t<decltype(all)>::value_type> kept;
    for (const auto& value : all) if (chosen.empty() || value <= limit) kept.push_back(value);
    if (kept.empty()) return;
    rows.now = frame.filter(at.eq(kept.back()));
    if (kept.size() >= 2) rows.before = frame.filter(at.eq(kept[kept.size() - 2]));
  };
  if (at.kind() == pluss::table::ShelfKind::Series) {
    const auto stamps = at.as_series().items<double>();
    split(std::set<double>(stamps.begin(), stamps.end()), chosen.empty() ? 0.0 : std::strtod(chosen.c_str(), nullptr));
  } else {
    auto values = flash::detail::note_values(at.as_note());
    split(std::set<std::string>(values.begin(), values.end()), chosen);
  }
  return rows;
}

// A number as a statement cell reads it. A General format keeps the digits of the number, so it is written the way the
// shared file writes it: grouped, rounded to the decimals a reader can use, with no trailing zeros. Any other format is
// the format's own.
std::string readable_number(double value, const NumberFormat& format) {
  std::ostringstream plain;
  plain << std::setprecision(15) << value;
  if (!format_is_general(format)) return format_number_text(plain.str(), format);
  NumberFormat grouped = format;
  grouped.style = "decimal";
  grouped.decimals = EditorPolicy::general_decimals;
  auto written = format_number_text(plain.str(), grouped);
  if (written.find('.') != std::string::npos) {
    while (written.back() == '0') written.pop_back();
    if (written.back() == '.') written.pop_back();
  }
  return written == "-0" ? std::string("0") : written;
}

// A statement: the totals of the columns its lines read, for each value of the group in order, then each line's formula on
// those totals. The result is the lines as rows and the group values as columns, with the change of the last two beside them.
std::string statement_data(const operations::Frame& rows_frame, const TableSummary& spec, const FormatOf& plain_format,
                           const charts::Settings& settings) {
  TableSummary totals_spec = spec;
  totals_spec.columns = spec.inputs();
  totals_spec.lines.clear();
  totals_spec.ratios.clear();
  const auto totals = operations::apply(summarize_table(rows_frame, totals_spec), "sort", {spec.group, "Ascending", "Last"});
  const auto groups = cell_column(totals.features(spec.group));
  const auto count = totals.ncases();
  // The groups shown, in order: all of them, or only the period the page picks and the one before it.
  std::vector<std::int64_t> shown_groups;
  if (spec.previous) {
    const auto chosen = setting(settings, "periodChosen", {});
    const auto key = [&](std::int64_t i) { return pluss::table::detail::valid_at(groups, i) ? display_value(groups, i) : std::string(); };
    const auto before_limit = [&](std::int64_t i) {
      if (chosen.empty()) return true;
      const auto text = key(i);   // the end pointers below point into these strings, so they must outlive the calls
      char* end_a = nullptr; char* end_b = nullptr;
      const auto a = std::strtod(text.c_str(), &end_a), b = std::strtod(chosen.c_str(), &end_b);
      return *end_a == '\0' && *end_b == '\0' && !text.empty() ? a <= b : text <= chosen;
    };
    std::vector<std::int64_t> eligible;
    for (std::int64_t i = 0; i < count; ++i) if (before_limit(i)) eligible.push_back(i);
    if (eligible.empty()) for (std::int64_t i = 0; i < count; ++i) eligible.push_back(i);
    shown_groups.push_back(eligible.back());
    if (eligible.size() >= 2) shown_groups.push_back(eligible[eligible.size() - 2]);
  } else for (std::int64_t i = 0; i < count; ++i) shown_groups.push_back(i);
  // A reader can rename the fixed headers (Line, Change, Change %) in the table's column names, like any other column.
  const auto labels = column_labels(settings);
  // The column keeps its own name (cell rules and the change arrows go by it); the label is what the reader sees.
  const auto fixed_column = [&](const std::string& fixed, bool numeric) {
    const auto at = labels.find(fixed);
    return "{\"name\":" + json_string(fixed) + (at == labels.end() ? std::string() : ",\"label\":" + json_string(at->second)) + ",\"numeric\":" + (numeric ? "true" : "false") + "}";
  };
  std::string columns = "[" + fixed_column("Line", false);
  for (std::size_t k = 0; k < shown_groups.size(); ++k) {
    const auto i = shown_groups[k];
    const auto name = spec.previous && k == 1 ? spec.benchmark
                    : pluss::table::detail::valid_at(groups, i) ? display_value(groups, i) : std::string("\xe2\x80\x94");
    columns += ",{\"name\":" + json_string(name) + ",\"numeric\":true}";
  }
  const bool change = (spec.change || spec.previous) && (spec.previous ? shown_groups.size() >= 2 : count >= 2);
  if (change) columns += "," + fixed_column("Change", true) + "," + fixed_column("Change %", true);
  columns += "]";
  NumberFormat percent;
  percent.style = "percent";
  percent.decimals = EditorPolicy::ratio_percent_decimals;
  const auto text = [](double value) { std::ostringstream plain; plain << std::setprecision(15) << value; return plain.str(); };
  // Amounts can be written in thousands, millions or billions with no letter after them, and percents and changes as plain numbers.
  const auto* unit = find_number_scale(setting(settings, "tableUnit", "none"));
  if (!unit) throw pluss::Error("Choose a unit: none, thousands, millions or billions");
  const bool scaled = unit->divisor != 1.0;
  const bool plain_style = setting(settings, "tableChangeStyle", "percent") == "number";
  NumberFormat decimal;
  decimal.style = "decimal";
  decimal.decimals = setting(settings, "tableRatioPlaces", "").empty() ? EditorPolicy::ratio_decimals : std::stoi(setting(settings, "tableRatioPlaces", ""));
  std::string rows = "[", raw = "[";
  const auto number = [&](double value) { return std::isfinite(value) ? text(value) : std::string("null"); };
  for (std::size_t l = 0; l < spec.lines.size(); ++l) {
    const auto& line = spec.lines[l];
    const auto result = evaluate_formula(line.expression, totals);
    const auto* shelf = std::get_if<pluss::table::Shelf>(&result);
    if (!shelf || shelf->size() != count) throw pluss::Error("The formula of " + line.label + " must give one number for each " + spec.group);
    const auto column = cell_column(*shelf);
    const auto format = statement_format(line, percent, plain_format(line.inputs().front()));
    std::vector<double> values(static_cast<std::size_t>(count), std::numeric_limits<double>::quiet_NaN());
    for (std::int64_t i = 0; i < count; ++i)
      if (pluss::table::detail::valid_at(column, i)) values[static_cast<std::size_t>(i)] = std::stod(display_value(column, i, true));
    // An amount is divided by the unit; a percent line is a plain number when the page asks for that.
    const bool amount = !line.percent && !line.rate;
    const auto shown = [&](double value, const NumberFormat& as) {
      if (!std::isfinite(value)) return std::string("null");
      if (amount && scaled) return json_string(readable_number(value / unit->divisor, decimal));
      if (line.rate && scaled) return json_string(readable_number(value, decimal));   // a per-unit value keeps its own scale, in the same decimals
      if (line.percent && plain_style) return json_string(readable_number(value * 100.0, decimal));
      return json_string(readable_number(value, as));
    };
    rows += (l ? ",[" : "[") + json_string(line.label);
    raw += (l ? ",[" : "[") + std::string("null");   // the numbers behind the cells, for the colour each cell earns under a cell rule
    for (const auto i : shown_groups) {
      rows += "," + shown(values[static_cast<std::size_t>(i)], format);
      raw += "," + number(values[static_cast<std::size_t>(i)]);
    }
    if (change) {
      const double last = values[static_cast<std::size_t>(spec.previous ? shown_groups[0] : count - 1)],
                   before = values[static_cast<std::size_t>(spec.previous ? shown_groups[1] : count - 2)], difference = last - before;
      rows += "," + shown(difference, format);
      const bool no_change = before == 0.0 || (line.percent && !plain_style);
      rows += "," + (no_change ? std::string("null")
                   : plain_style ? (std::isfinite(difference) ? json_string(readable_number(difference / std::abs(before) * 100.0, decimal)) : std::string("null"))
                                 : shown(difference / std::abs(before), percent));
      raw += "," + number(difference) + "," + (no_change ? std::string("null") : number(difference / std::abs(before)));
    }
    rows += "]";
    raw += "]";
  }
  rows += "]";
  raw += "]";
  return "{\"data\":true,\"table\":{\"columns\":" + columns + ",\"rows\":" + rows + ",\"raw\":" + raw + ",\"cf\":" + cell_rule_json(settings) +
         ",\"cf2\":" + cell_rule_json(settings, "2") + ",\"cf3\":" + cell_rule_json(settings, "3") + ",\"cf4\":" + cell_rule_json(settings, "4") + ",\"missing\":" + json_string(setting(settings, "missingText", "\xe2\x80\x94")) +
         ",\"totals\":null,\"totalLabel\":\"none\",\"sort\":\"\",\"descending\":false,\"available\":[]},\"shown\":" + std::to_string(spec.lines.size()) +
         ",\"categories\":" + std::to_string(spec.lines.size()) + ",\"unit\":\"lines\",\"window\":\"First\",\"rows\":" + std::to_string(rows_frame.ncases()) + "}";
}

// The Table visual: the chosen columns of the page's rows, sorted and limited, with an optional totals row. It always
// says how many rows exist, so a cut is never silent.
// The rows a table shows before the rest scrolls; zero shows every row.
std::int64_t visible_rows(const charts::Settings& settings) {
  return std::clamp<std::int64_t>(std::stoll(setting(settings, "tableVisible", std::to_string(EditorPolicy::table_visible_rows))), 0, EditorPolicy::table_max_rows);
}

std::string table_data(const operations::Frame& rows_frame, const std::string&, const std::string&, const std::string&,
                       const FormatOf& plain_format, const charts::Settings& settings);
// A table can show its totals in thousands, millions or billions with no letter after them (the header says which): the format of a
// total then reads in that unit with the decimals of the table's ratios.
// The card may read in a form of its own (a share as a percent, a plain number with chosen decimals) instead of the column's.
NumberFormat kpi_format(NumberFormat format, const charts::Settings& settings) {
  if (const auto style = setting(settings, "kpiStyle", "column"); style != "column") {
    format.style = style;
    format.scale = "none";
    format.decimals = EditorPolicy::ratio_percent_decimals;
  }
  if (const auto places = setting(settings, "kpiPlaces", ""); !places.empty()) format.decimals = std::stoi(places);
  return format;
}

NumberFormat in_table_unit(NumberFormat format, const charts::Settings& settings) {
  const auto* unit = find_number_scale(setting(settings, "tableUnit", "none"));
  if (!unit) throw pluss::Error("Choose a unit: none, thousands, millions or billions");
  if (unit->divisor == 1.0) return format;
  format.style = "decimal";
  format.scale = std::string(unit->name);
  format.show_unit = false;
  format.decimals = setting(settings, "tableRatioPlaces", "").empty() ? EditorPolicy::ratio_decimals : std::stoi(setting(settings, "tableRatioPlaces", ""));
  return format;
}
// The detail rows under each row of a summary: the same columns, one row for each value of `detail` among the rows of that group.
std::string detail_rows(const operations::Frame& rows_frame, const TableSummary& summary, const std::vector<std::string>& parents,
                        const FormatOf& plain_format, charts::Settings settings, const std::string& detail) {
  if (detail == summary.group) throw pluss::Error("The detail rows need a column other than the rows themselves");
  settings["tableGroup"] = detail;
  settings["tableGroup2"] = "";
  settings["tableTotals"] = "none";
  const auto at = rows_frame.features(summary.group);
  std::string all = "[";
  for (std::size_t i = 0; i < parents.size(); ++i) {
    all += i ? "," : "";
    const auto& text = parents[i];
    if (text.empty()) { all += "[]"; continue; }
    const auto part = at.kind() == pluss::table::ShelfKind::Series ? rows_frame.filter(at.eq(std::strtod(text.c_str(), nullptr))) : rows_frame.filter(at.eq(text));
    const auto json = table_data(part, {}, {}, {}, plain_format, settings);
    const auto from = json.find("\"rows\":[") + 7;   // the rows of the table, which come after its columns
    int depth = 0;
    std::size_t end = from;
    for (; end < json.size(); ++end) {
      if (json[end] == '[') ++depth;
      else if (json[end] == ']' && --depth == 0) break;
    }
    all += json.substr(from, end - from + 1);
  }
  return all + "]";
}

std::string table_data(const operations::Frame& rows_frame, const std::string&, const std::string&, const std::string&,
                       const FormatOf& plain_format, const charts::Settings& settings) {
  const auto summary = table_summary(settings);
  if (summary.active() && summary.statement()) return statement_data(rows_frame, summary, plain_format, settings);
  PeriodRows periods;
  if (summary.active() && summary.compares()) periods = period_rows(rows_frame, summary.period, setting(settings, "periodChosen", {}));
  if (summary.active() && summary.compares() && !periods.now) throw pluss::Error("The period column has no rows");
  const auto summed = !summary.active() ? rows_frame
                    : summary.compares() ? summarize_table(*periods.now, summary, periods.before ? &*periods.before : nullptr)
                                      : summarize_table(rows_frame, summary);
  const auto& frame = summed;
  const FormatOf format_of = [&](const std::string& name) {
    const auto* ratio = summary.active() ? (summary.delta_named(name) ? summary.delta_named(name) : summary.ratio_named(name)) : nullptr;
    if (summary.active() && summary.percent_source(name)) return summary.percent_format();
    if (ratio) return ratio->format();
    return summary.active() && name != summary.group && frame.features(name).kind() == pluss::table::ShelfKind::Series ? in_table_unit(plain_format(name), settings) : plain_format(name);
  };
  const auto& available = frame.features();
  const auto chosen = summary.active() ? std::string("x") : setting(settings, "tableColumns", "");
  std::vector<std::string> names = summary.active() ? summary.labels() : chosen.empty() ? std::vector<std::string>{} : operations::split_list(chosen);
  if (chosen.empty())
    for (std::size_t i = 0; i < std::min(available.size(), EditorPolicy::table_max_columns); ++i) names.push_back(available[i]);
  for (const auto& name : names)
    if (std::find(available.begin(), available.end(), name) == available.end()) throw pluss::Error("Unknown column " + name);
  // A table can show some of its columns, in an order of its own: a ratio, or the change of one, can sit between plain columns.
  if (const auto order = setting(settings, "tableOrder", ""); !order.empty()) {
    std::vector<std::string> picked;
    for (std::size_t from = 0; from <= order.size();) {
      const auto end = std::min(order.find(',', from), order.size());
      auto piece = order.substr(from, end - from);
      from = end + 1;
      const auto first = piece.find_first_not_of(" \t");
      if (first == std::string::npos) continue;
      piece = piece.substr(first, piece.find_last_not_of(" \t") - first + 1);
      if (std::find(names.begin(), names.end(), piece) == names.end()) throw pluss::Error("Unknown column " + piece);
      picked.push_back(std::move(piece));
    }
    if (!picked.empty()) names = std::move(picked);
  }
  if (names.empty()) throw pluss::Error("Choose at least one column");
  const auto sort = setting(settings, "tableSort", "");
  const bool descending = setting(settings, "tableDescending", "false") == "true";
  if (!sort.empty() && std::find(available.begin(), available.end(), sort) == available.end())
    throw pluss::Error("Unknown column " + sort);
  const auto ordered = sort.empty() ? frame : operations::apply(frame, "sort", {sort, descending ? "Descending" : "Ascending", "Last"});
  const auto limit = std::min<std::int64_t>(std::stoll(setting(settings, "tableLimit", std::to_string(EditorPolicy::table_default_rows))),
                                            EditorPolicy::table_max_rows);
  const auto total_rows = ordered.ncases();
  const auto shown = total_rows <= limit ? ordered : ordered.slice(0, limit);
  const auto totals = setting(settings, "tableTotals", "none");
  std::string columns = "[", header_row;
  std::vector<pluss::table::Shelf> shelves;
  const auto labels = column_labels(settings);
  for (const auto& name : names) {
    shelves.push_back(cell_column(shown.features(name)));
    const bool numeric = shelves.back().kind() == pluss::table::ShelfKind::Series;
    const auto named = labels.find(name);
    columns += (columns.size() > 1 ? "," : "") + std::string("{\"name\":") + json_string(name) + ",\"label\":" + json_string(named == labels.end() ? name : named->second) +
               ",\"numeric\":" + (numeric ? "true" : "false") + "}";
  }
  columns += "]";
  std::string rows = "[";
  for (std::int64_t row = 0; row < shown.ncases(); ++row) {
    rows += (row ? ",[" : "[");
    for (std::size_t c = 0; c < names.size(); ++c) rows += (c ? "," : "") + cell_json(shelves[c], row, format_of(names[c]));
    rows += "]";
  }
  rows += "]";
  const auto cf = cell_rule_json(settings), cf2 = cell_rule_json(settings, "2"), cf3 = cell_rule_json(settings, "3"), cf4 = cell_rule_json(settings, "4");
  // A table can open each of its rows into the rows of a second column ("Then by"), counted in the same columns.
  std::string children = "null";
  if (const auto detail = setting(settings, "tableGroup2", ""); summary.active() && !detail.empty() && !summary.statement() && names.front() == summary.group) {
    std::vector<std::string> parents;
    for (std::int64_t row = 0; row < shown.ncases(); ++row)
      parents.push_back(pluss::table::detail::valid_at(shelves[0], row) ? display_value(shelves[0], row, true) : std::string());
    children = detail_rows(rows_frame, summary, parents, plain_format, settings, detail);
  }
  std::string raw = "null";
  if (cf != "null" || cf2 != "null" || cf3 != "null" || cf4 != "null") {   // the numbers behind the formatted cells, for the colour each cell earns
    raw = "[";
    for (std::int64_t row = 0; row < shown.ncases(); ++row) {
      raw += row ? ",[" : "[";
      for (std::size_t c = 0; c < names.size(); ++c) {
        const bool numeric = shelves[c].kind() == pluss::table::ShelfKind::Series;
        raw += (c ? "," : "") + (numeric && pluss::table::detail::valid_at(shelves[c], row) ? json_string(display_value(shelves[c], row, true)) : std::string("null"));
      }
      raw += "]";
    }
    raw += "]";
  }
  std::string footer = "null";
  if (totals != "none") {
    // "Total only the rows shown" totals the groups the table lists (its top rows) instead of every group: the sums of each ratio's two
    // columns are taken over those groups only, and a share adds up to the part of the whole they hold.
    const bool shown_only = setting(settings, "tableTotalShown", "false") == "true" && summary.active() && !summary.statement() && names.front() == summary.group;
    std::set<std::string> listed;
    if (shown_only)
      for (std::int64_t row = 0; row < shown.ncases(); ++row)
        if (pluss::table::detail::valid_at(shelves[0], row)) listed.insert(display_value(shelves[0], row, true));
    footer = "[";
    for (std::size_t c = 0; c < names.size(); ++c) {
      footer += c ? "," : "";
      const auto column = (shown_only ? shown : ordered).features(names[c]);
      if (column.kind() != pluss::table::ShelfKind::Series) { footer += "null"; continue; }
      const auto values = column.as_series();
      // The total of a ratio is the ratio of the totals, and the total of its change is the change of those; a sum of ratios means nothing.
      const auto ratio_total = [&](const operations::Frame& rows, const TableRatio& ratio) {
        return calculated_total(rows, summary.group, ratio, shown_only && &rows == &rows_frame ? &listed : nullptr);
      };
      const TableRatio* shown_ratio = summary.active() ? summary.ratio_named(names[c]) : nullptr;
      const TableRatio* shown_change = summary.active() ? summary.delta_named(names[c]) : nullptr;
      double value = totals == "sum" ? values.sum().item<double>() : totals == "mean" ? values.mean().item<double>()
                   : totals == "min" ? values.min().item<double>() : values.max().item<double>();
      if (totals == "sum" && shown_ratio) value = ratio_total(summary.compares() ? *periods.now : rows_frame, *shown_ratio);
      if (totals == "sum" && summary.active() && summary.percent_source(names[c])) {   // the change of the totals, as a percent
        const auto& source = *summary.percent_source(names[c]);
        const auto total = [&](const operations::Frame& rows) {
          const auto* ratio = summary.ratio_named(source);
          return ratio ? ratio_total(rows, *ratio) : rows.features(source).as_series().sum().item<double>();
        };
        value = periods.before && total(*periods.before) != 0.0 ? (total(*periods.now) - total(*periods.before)) / std::abs(total(*periods.before)) * 100.0
                                                                 : std::numeric_limits<double>::quiet_NaN();
      }
      if (totals == "sum" && shown_change) value = periods.before ? ratio_total(*periods.now, *shown_change) - ratio_total(*periods.before, *shown_change)
                                                                   : std::numeric_limits<double>::quiet_NaN();
      const auto format = format_of(names[c]);
      if (!std::isfinite(value)) { footer += "null"; continue; }
      if (format.style == "general") {  // plain, like the column's own cells (a year or an id must not be grouped)
        std::ostringstream plain;
        plain << std::setprecision(12) << value;
        footer += json_string(plain.str());
      } else footer += json_string(kpi::display(value, format));
    }
    footer += "]";
  }
  std::string all = "[";
  for (std::size_t i = 0; i < available.size(); ++i) all += (i ? "," : "") + json_string(available[i]);
  all += "]";
  return "{\"data\":true,\"table\":{\"columns\":" + columns + ",\"rows\":" + rows + ",\"children\":" + children + ",\"raw\":" + raw + ",\"cf\":" + cf + ",\"cf2\":" + cf2 + ",\"cf3\":" + cf3 + ",\"cf4\":" + cf4 + ",\"missing\":" + json_string(setting(settings, "missingText", "\xe2\x80\x94")) + ",\"totals\":" + footer +
         ",\"totalLabel\":" + json_string(totals) + ",\"sort\":" + json_string(sort) + ",\"descending\":" + (descending ? "true" : "false") +
         ",\"available\":" + all + "},\"fill\":" + (setting(settings, "tableFill", "false") == "true" ? "true" : "false") + ",\"visible\":" + std::to_string(visible_rows(settings)) + ",\"shown\":" + std::to_string(shown.ncases()) + ",\"categories\":" + std::to_string(total_rows) +
         ",\"unit\":\"rows\",\"window\":\"First\",\"rows\":" + std::to_string(frame.ncases()) + "}";
}

// The Parameter choices visual: the names of the choice parameters it shows, in the order given. The browser draws each as a
// group of options with the current one marked, and a press sets the parameter; the engine only validates the names.
std::string choices_data(const operations::Frame& frame, const std::string&, const std::string&, const std::string&,
                         const FormatOf&, const charts::Settings& settings) {
  std::string names;
  const auto written = setting(settings, "choiceNames", {});
  for (std::size_t start = 0, at = 0; at != std::string::npos; start = at + 1) {
    at = written.find(',', start);
    auto part = written.substr(start, at == std::string::npos ? at : at - start);
    part.erase(0, part.find_first_not_of(' '));
    if (part.empty()) continue;
    part.erase(part.find_last_not_of(' ') + 1);
    names += (names.empty() ? "" : ",") + json_string(part);
  }
  if (names.empty()) throw pluss::Error("Name the choice parameters to show");
  return "{\"data\":true,\"choices\":{\"names\":[" + names + "],\"size\":" + json_string(setting(settings, "choiceSize", "14")) +
         "},\"shown\":0,\"categories\":0,\"unit\":\"rows\",\"window\":\"First\",\"rows\":" + std::to_string(frame.ncases()) + ",\"caption\":\"\"}";
}

// The Matrix visual: one value for each pair of a row column and a column column, computed by the engine's pivot (the
// same operation as the Pivot step), with optional totals computed from the rows, not from the cells.
std::string matrix_data(const operations::Frame& frame, const std::string& group, const std::string& measure,
                        const std::string& across, const FormatOf& format_of, const charts::Settings& settings) {
  if (across == group) throw pluss::Error("Choose different row and column columns");
  auto aggregate = setting(settings, "matrixAggregate", "sum");
  auto title = aggregate;
  title.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(title.front())));
  const auto pivoted = operations::apply(frame, "pivot", {group, across, measure, title});
  if (!pivoted.ncases()) throw pluss::Error("No rows available for this page");
  const auto& features = pivoted.features();
  const auto row_names = flash::detail::note_values(pivoted.features(group).as_note());
  const auto format = format_of(measure);
  const auto number = [&](double value) {
    return std::isfinite(value) ? json_string(kpi::display(value, format)) : std::string("null");
  };
  const auto raw = [](double value) {
    if (!std::isfinite(value)) return std::string("null");
    std::ostringstream out;
    out << std::setprecision(15) << value;
    return out.str();
  };
  std::vector<std::string> column_names;
  std::vector<std::vector<double>> columns;
  for (const auto& name : features) {
    if (name == group) continue;
    column_names.push_back(name);
    columns.push_back(pivoted.features(name).as_series().items<double>());
  }
  const auto totals_by = [&](const std::string& key) {
    std::map<std::string, double> out;
    const auto summary = operations::apply(frame, "group_summary", {key, measure, aggregate});
    const auto keys = flash::detail::note_values(summary.features(summary.features()[0]).as_note());
    const auto values = summary.features(summary.features().back()).as_series().items<double>();
    for (std::size_t i = 0; i < keys.size(); ++i) out[keys[i]] = values[i];
    return out;
  };
  const bool row_totals = setting(settings, "matrixRowTotals", "false") == "true";
  const bool column_totals = setting(settings, "matrixColumnTotals", "false") == "true";
  const auto by_row = row_totals ? totals_by(group) : std::map<std::string, double>{};
  const auto by_column = column_totals ? totals_by(across) : std::map<std::string, double>{};
  const auto values = frame.features(measure).as_series();
  const double grand = aggregate == "sum" ? values.sum().item<double>() : aggregate == "mean" ? values.mean().item<double>()
                                                                                              : values.median().item<double>();
  std::string cells = "[", plain = "[", rows = "[", names = "[";
  double low = std::numeric_limits<double>::infinity(), high = -low;
  for (std::size_t r = 0; r < row_names.size(); ++r) {
    rows += (r ? "," : "") + json_string(row_names[r]);
    cells += r ? ",[" : "[";
    plain += r ? ",[" : "[";
    for (std::size_t c = 0; c < columns.size(); ++c) {
      const double value = columns[c][r];
      cells += (c ? "," : "") + number(value);
      plain += (c ? "," : "") + raw(value);
      if (std::isfinite(value)) { low = std::min(low, value); high = std::max(high, value); }
    }
    cells += "]";
    plain += "]";
  }
  cells += "]"; plain += "]"; rows += "]";
  for (std::size_t c = 0; c < column_names.size(); ++c) names += (c ? "," : "") + json_string(column_names[c]);
  names += "]";
  std::string row_sums = "null", column_sums = "null";
  if (row_totals) {
    row_sums = "[";
    for (std::size_t r = 0; r < row_names.size(); ++r) row_sums += (r ? "," : "") + (by_row.count(row_names[r]) ? number(by_row.at(row_names[r])) : std::string("null"));
    row_sums += "]";
  }
  if (column_totals) {
    column_sums = "[";
    for (std::size_t c = 0; c < column_names.size(); ++c) column_sums += (c ? "," : "") + (by_column.count(column_names[c]) ? number(by_column.at(column_names[c])) : std::string("null"));
    column_sums += "]";
  }
  return "{\"data\":true,\"matrix\":{\"rows\":" + rows + ",\"columns\":" + names + ",\"cells\":" + cells + ",\"values\":" + plain +
         ",\"low\":" + raw(low) + ",\"high\":" + raw(high) + ",\"rowTotals\":" + row_sums + ",\"columnTotals\":" + column_sums +
         ",\"grand\":" + ((row_totals || column_totals) ? number(grand) : std::string("null")) +
         ",\"cf\":" + cell_rule_json(settings) + ",\"missing\":" + json_string(setting(settings, "missingText", "\xe2\x80\x94")) + ",\"aggregate\":" + json_string(aggregate) + ",\"scale\":" + (setting(settings, "matrixScale", "false") == "true" ? "true" : "false") +
         "},\"shown\":" + std::to_string(row_names.size()) + ",\"categories\":" + std::to_string(row_names.size()) +
         ",\"unit\":\"rows\",\"window\":\"First\",\"rows\":" + std::to_string(frame.ncases()) + ",\"caption\":" + json_string(title + " of " + measure) + "}";
}

// The columns of a breakdown: the plot's own column, then the levels it opens into.
std::vector<std::string> breakdown_levels(const std::string& group, const charts::Settings& settings) {
  auto levels = operations::split_list(setting(settings, "levels", {}));
  if (levels.empty()) levels.push_back(group);
  return levels;
}

std::string node_json(const breakdown::Node& node, double parent, const NumberFormat& format) {
  std::string children = "[";
  for (std::size_t i = 0; i < node.children.size(); ++i) children += (i ? "," : "") + node_json(node.children[i], node.value, format);
  children += "]";
  const double share = std::isfinite(node.value) && std::isfinite(parent) && parent != 0.0 ? node.value / parent : 0.0;
  std::ostringstream plain;
  plain << std::setprecision(15) << (share < 0.0 ? 0.0 : share);
  return "{\"label\":" + json_string(node.label) + ",\"text\":" + (std::isfinite(node.value) ? json_string(kpi::display(node.value, format)) : std::string("null")) +
         ",\"share\":" + plain.str() + ",\"hidden\":" + std::to_string(node.hidden) + ",\"children\":" + children + "}";
}

// The Decomposition tree: one statistic of a number, opened into its parts by each level in turn.
std::string tree_data(const operations::Frame& frame, const std::string& group, const std::string& measure, const std::string&,
                      const FormatOf& format_of, const charts::Settings& settings) {
  if (!frame.ncases()) throw pluss::Error("No rows available for this page");
  const auto statistic = setting(settings, "treeStatistic", "sum");
  const auto levels = breakdown_levels(group, settings);
  const auto branches = static_cast<std::size_t>(std::stoul(setting(settings, "treeBranches", std::to_string(EditorPolicy::tree_branches))));
  const auto depth = static_cast<std::size_t>(std::stoul(setting(settings, "treeDepth", std::to_string(EditorPolicy::tree_depth))));
  const auto total = aggregate_of(frame.features(measure).as_series(), statistic);
  const auto root = breakdown::tree(frame, levels, measure, statistic, total, measure, branches, depth);
  const auto format = format_of(measure);
  std::string names = "[";
  for (std::size_t i = 0; i < levels.size() && i < depth; ++i) names += (i ? "," : "") + json_string(levels[i]);
  names += "]";
  return "{\"data\":true,\"tree\":{\"measure\":" + json_string(measure) + ",\"statistic\":" + json_string(statistic) + ",\"levels\":" + names +
         ",\"root\":" + node_json(root, total, format) + "},\"shown\":" + std::to_string(frame.ncases()) + ",\"categories\":" + std::to_string(frame.ncases()) +
         ",\"unit\":\"rows\",\"window\":\"First\",\"rows\":" + std::to_string(frame.ncases()) +
         ",\"caption\":" + json_string(statistic + " of " + measure + " by " + levels.front()) + "}";
}

// Key influencers: the values of the plot's columns that move the number the most, with how far.
std::string influencers_data(const operations::Frame& frame, const std::string& group, const std::string& measure, const std::string&,
                             const FormatOf& format_of, const charts::Settings& settings) {
  if (!frame.ncases()) throw pluss::Error("No rows available for this page");
  const auto listed = static_cast<std::size_t>(std::stoul(setting(settings, "influenceListed", std::to_string(EditorPolicy::influencer_listed))));
  const auto min_rows = static_cast<std::size_t>(std::stoul(setting(settings, "influenceMinRows", std::to_string(EditorPolicy::influencer_min_rows))));
  const auto found = breakdown::influencers(frame, breakdown_levels(group, settings), measure, min_rows, EditorPolicy::influencer_max_values, listed);
  const auto format = format_of(measure);
  const auto plain = [](double value) { std::ostringstream out; out << std::setprecision(15) << value; return out.str(); };
  const double top = found.empty() ? 1.0 : found.front().strength;
  std::string items = "[";
  for (std::size_t i = 0; i < found.size(); ++i) {
    const auto& item = found[i];
    const bool higher = item.average >= item.others;
    items += std::string(i ? "," : "") + "{\"column\":" + json_string(item.column) + ",\"value\":" + json_string(item.value) + ",\"rows\":" + std::to_string(item.rows) +
             ",\"average\":" + json_string(kpi::display(item.average, format)) + ",\"others\":" + json_string(kpi::display(item.others, format)) +
             ",\"higher\":" + (higher ? "true" : "false") + ",\"change\":" +
             (item.others != 0.0 ? plain(100.0 * (item.average - item.others) / std::abs(item.others)) : std::string("null")) +
             ",\"strength\":" + plain(item.strength) + ",\"share\":" + plain(item.strength / top) + "}";
  }
  items += "]";
  return "{\"data\":true,\"influencers\":{\"measure\":" + json_string(measure) + ",\"items\":" + items + "},\"shown\":" + std::to_string(frame.ncases()) +
         ",\"categories\":" + std::to_string(frame.ncases()) + ",\"unit\":\"rows\",\"window\":\"First\",\"rows\":" + std::to_string(frame.ncases()) +
         ",\"caption\":" + json_string("What moves " + measure) + "}";
}

constexpr charts::Capabilities spatial_plot{charts::Dimensions::Spatial};
struct PlotKind {
  std::string_view id, label;
  std::string_view mark;
  const PlotFamily& family;
  PlotOrder order;
  charts::Capabilities capabilities{};
  std::string_view description{};
  CardDraw card = nullptr;
  RaceDraw race = nullptr;
  DataDraw data = nullptr;
  constexpr bool has_z() const { return capabilities.dimensions == charts::Dimensions::Spatial || !family.depth_label.empty(); }
  // How the plot is drawn on axes, or null for a card, a race or a table of text.
  constexpr const DrawKind* drawn() const { return find_draw(id); }
  bool is_grid() const { return drawn() && drawn()->grid; }
  bool is_spatial() const { return drawn() && drawn()->spatial; }
  bool is_numeric() const { return drawn() && drawn()->numeric; }
  bool is_values() const { return drawn() && drawn()->values; }
  bool on_axes() const { return drawn() != nullptr; }
  std::string depth_message() const {
    if (!family.depth_label.empty()) {
      std::string label{family.depth_label};
      label.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(label.front())));
      return std::string("Choose a ") + (family.depth_numeric ? "numeric " : "text ") + label + " column";
    }
    return is_grid() ? "Choose a text depth column" : "Choose a numeric Z column";
  }
  void check_depth(const std::string& z) const {
    if (has_z() != !z.empty()) throw pluss::Error(has_z() ? depth_message() : "This plot has no Z axis");
  }
};

// A card of written words. A line beginning "# " is a heading, one beginning "- " is a bullet, the same set in by a space or a tab
// is a sub bullet, any other is a paragraph; a blank line leaves a gap. Each level has its own marker, size and colour. The browser
// wraps the words; the picture's height follows from how many lines the text is expected to take.
std::string text_card(const pluss::Series&, const NumberFormat&, const charts::Settings& settings) {
  const auto body = setting(settings, "textBody", {});
  const double size = number_setting(settings, "textSize", 16.0);
  const bool centred = setting(settings, "textAlign", "left") == "centre";
  const double width = EditorPolicy::text_card_width - 2.0 * EditorPolicy::text_card_padding;
  const double per_line = std::max(1.0, width / (size * EditorPolicy::text_glyph_share));
  const auto number = [](double value) { std::ostringstream n; n << value; return n.str(); };
  const std::string gap = number(EditorPolicy::text_paragraph_gap);
  // A marker's look for one level: its character, its size as a share of the text, its colour, and the width of its box in em.
  struct Look { std::string_view reference; double scale; std::string colour; double box; };
  const auto look = [&](const char* marker, const char* size_key, const char* colour_key) {
    const auto name = setting(settings, marker, std::string(EditorPolicy::text_markers.front().name));
    const auto found = std::find_if(EditorPolicy::text_markers.begin(), EditorPolicy::text_markers.end(),
                                    [&](const auto& entry) { return entry.name == name; });
    if (found == EditorPolicy::text_markers.end()) throw pluss::Error("Choose a bullet marker from the list");
    const double scale = number_setting(settings, size_key, 100.0) / 100.0;
    if (!(scale > 0.0)) throw pluss::Error("The bullet size must be above zero");
    auto colour = setting(settings, colour_key, EditorPolicy::text_ink);
    const bool hex = colour.size() > 1 && colour.front() == '#' &&
                     std::all_of(colour.begin() + 1, colour.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
    if (!hex) colour = EditorPolicy::text_ink;
    return Look{found->reference, scale, colour, EditorPolicy::text_marker_width * scale + EditorPolicy::text_marker_gap};
  };
  const std::array<Look, EditorPolicy::text_levels> levels{look("bulletMarker", "bulletSize", "bulletColour"),
                                                           look("subMarker", "subSize", "subColour")};
  std::string html;
  double lines = 0.0;
  std::istringstream in(body);
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) { html += "<div style=\"height:.6em\"></div>"; lines += 0.6; continue; }
    const auto lead = line.find_first_not_of(" \t");
    const auto rest = lead == std::string::npos ? std::string{} : line.substr(lead);
    const bool heading = lead == 0 && line.rfind("# ", 0) == 0, bullet = rest.rfind("- ", 0) == 0;
    const std::size_t level = bullet && lead > 0 ? 1 : 0;
    const auto text = html_escape(heading ? line.substr(2) : bullet ? rest.substr(2) : line);
    const double scale = heading ? 1.25 : 1.0;
    lines += std::ceil(static_cast<double>(line.size()) / (per_line / scale)) * scale;
    lines += EditorPolicy::text_paragraph_gap / EditorPolicy::text_line_height;   // the space after each paragraph
    html += std::string("<p style=\"margin:0 0 ") + gap + "em;" + (heading ? "font-weight:700;font-size:1.25em;" : "");
    if (bullet) {
      // A sub bullet starts where the bullet's words start; the marker hangs in a box of its own width.
      const double indent = level ? levels[0].box : 0.0, box = levels[level].box, own = levels[level].scale;
      html += "padding-left:" + number(indent + box) + "em;text-indent:-" + number(box) + "em;\"><span style=\"display:inline-block;" +
              "width:" + number(box / own) + "em;text-indent:0;font-size:" + number(own * 100.0) + "%;line-height:0;color:" +
              levels[level].colour + "\">" + std::string(levels[level].reference) + "</span>" + text + "</p>";
    } else html += "\">" + text + "</p>";
  }
  const double height = lines * size * EditorPolicy::text_line_height + 2.0 * EditorPolicy::text_card_padding;
  std::ostringstream out;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << EditorPolicy::text_card_width << ' ' << height
      << "\" role=\"img\" aria-label=\"" << html_escape(setting(settings, "cardLabel", "Text")) << "\"><foreignObject x=\"" << EditorPolicy::text_card_padding << "\" y=\"" << EditorPolicy::text_card_padding
      << "\" width=\"" << width << "\" height=\"" << height - 2.0 * EditorPolicy::text_card_padding
      << "\"><div xmlns=\"http://www.w3.org/1999/xhtml\" style=\"font:" << size << "px/" << EditorPolicy::text_line_height
      << " sans-serif;color:#1f2d3d;text-align:" << (centred ? "center" : "left") << "\">" << html << "</div></foreignObject></svg>";
  return out.str();
}



// A picture or an animated image, shown whole or filling the card. The card is as high as the picture's shape makes it at the width chosen.
std::string picture_card(const pluss::Series&, const NumberFormat&, const charts::Settings& settings) {
  const auto data = setting(settings, "pictureData", {});
  if (data.empty()) throw pluss::Error("Choose a picture in the Picture section");
  const auto image = pluss::bi::editor::picture_file::read(data);
  const double share = number_setting(settings, "pictureWidth", 100.0) / 100.0;
  const double width = EditorPolicy::text_card_width * share;
  const double height = width * static_cast<double>(image.height) / static_cast<double>(image.width);
  const bool fill = setting(settings, "pictureFit", "whole picture") == "fill the card";
  std::ostringstream out;
  out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << width << ' ' << height << "\" role=\"img\" aria-label=\""
      << html_escape(setting(settings, "pictureDescription", "Picture")) << "\"><image width=\"" << width << "\" height=\"" << height
      << "\" preserveAspectRatio=\"" << (fill ? "xMidYMid slice" : "xMidYMid meet") << "\" href=\"" << data << "\"/></svg>";
  return out.str();
}

// The words that name a source: its author and year, then its title, publisher and address.
std::string citation_full(const charts::Settings& settings) {
  const auto author = setting(settings, "citeAuthor", {}), year = setting(settings, "citeYear", {}), title = setting(settings, "citeTitle", {});
  const auto publisher = setting(settings, "citePublisher", {}), address = setting(settings, "citeAddress", {});
  std::string out = author;
  if (!year.empty()) out += (out.empty() ? "" : " ") + std::string("(") + year + ")";
  for (const auto* part : {&title, &publisher, &address}) if (!part->empty()) out += (out.empty() ? "" : ". ") + *part;
  return out;
}

// A card that names one source, as "Author, Year", as its number in the bibliography, or in full. The page tells the card its number.
std::string citation_card(const pluss::Series& values, const NumberFormat& format, const charts::Settings& settings) {
  const auto show = setting(settings, "citeShow", "author and year");
  const auto author = setting(settings, "citeAuthor", {}), year = setting(settings, "citeYear", {});
  std::string line = show == "full" ? citation_full(settings)
                   : show == "number" ? "[" + setting(settings, "citeNumber", "1") + "]"
                   : "(" + author + (year.empty() ? "" : ", " + year) + ")";
  if (line == "()" ) line = "Add the author and year of a source";
  charts::Settings words = settings;
  words["textBody"] = line;
  words["textSize"] = setting(settings, "citeSize", "14");
  words["cardLabel"] = "Citation";
  return text_card(values, format, words);
}

// A card that lists the sources of every citation in the project; the page hands it the entries, one for each line.
std::string bibliography_card(const pluss::Series& values, const NumberFormat& format, const charts::Settings& settings) {
  std::string body;
  if (const auto title = setting(settings, "listTitle", "Sources"); !title.empty()) body = "# " + title + "\n";
  const auto entries = setting(settings, "listEntries", {});
  body += entries.empty() ? "No source is cited yet. Use Insert, Citation." : entries;
  charts::Settings words = settings;
  words["textBody"] = body;
  words["textSize"] = setting(settings, "listSize", "14");
  words["cardLabel"] = "Bibliography";
  return text_card(values, format, words);
}

// The headline of a KPI card: one aggregate of the column, compared with a target when one is set.
std::string kpi_card(const pluss::Series& values, const NumberFormat& format, const charts::Settings& settings) {
  const auto aggregate = setting(settings, "kpiAggregate", "sum");
  const auto value = [&] {
    if (aggregate == "count") return static_cast<double>(values.numel());
    const auto result = aggregate == "mean" ? values.mean() : aggregate == "median" ? values.median()
                      : aggregate == "min" ? values.min() : aggregate == "max" ? values.max() : values.sum();
    return result.item<double>();
  }();
  const auto background = setting(settings, "background", EditorPolicy::default_plot_background);
  // The card may read in a form of its own (a share as a percent, a plain number with chosen decimals) instead of the column's.
  NumberFormat own = kpi_format(format, settings);
  kpi::Card card{value, kpi::parse_target(setting(settings, "kpiTarget", {})),
                 setting(settings, "kpiBetter", "higher") == "lower" ? kpi::Better::Lower : kpi::Better::Higher,
                 &own, background};
  card.reference = setting(settings, "kpiReference", {});
  card.ink = setting(settings, "kpiInk", setting(settings, "ink", {}));
  card.unit = setting(settings, "kpiUnit", {});
  card.prefix = setting(settings, "kpiPrefix", {});
  card.benchmark = setting(settings, "kpiBenchmark", {});
  card.label = setting(settings, "kpiLabel", {});
  card.label_size = number_setting(settings, "kpiNameSize", 0.0) / 100;
  if (const auto icon = setting(settings, "kpiIcon", "none"); icon != "none") card.icon = icon;
  card.left = setting(settings, "kpiAlign", "centre") == "left";
  card.text = setting(settings, "kpiText", {});
  // The value of each period, written by the page as a comma list.
  std::istringstream trend(setting(settings, "kpiTrendValues", {}));
  for (std::string item; std::getline(trend, item, ',');) card.trend.push_back(std::stod(item));
  card.bars = setting(settings, "kpiTrendStyle", "line") == "bars";
  // A card on a canvas page is laid out for its own shape (width over height), not for the report's.
  if (const auto aspect = number_setting(settings, "kpiAspect", 0.0); aspect > 0) card.height = EditorPolicy::report_width / aspect;
  card.standard = setting(settings, "kpiParts", "true") != "false";
  // The text boxes: a JSON list, each with its frame as shares of the card, its text and how the text sits.
  if (const auto list = setting(settings, "kpiTexts", {}); !list.empty()) {
    const auto json = JsonReader(list).parse();
    if (!json || json->kind != Json::Kind::Array) throw pluss::Error("The text boxes must be a list");
    const auto number = [](const Json& item, std::string_view key) {
      const auto* value = item.get(key);
      if (!value) throw pluss::Error("A text box needs " + std::string(key));
      try { return std::stod(value->scalar); } catch (const std::exception&) { throw pluss::Error("A text box's " + std::string(key) + " must be a number"); }
    };
    for (const auto& item : json->array) {
      kpi::TextBox box;
      box.x = number(item, "x"); box.y = number(item, "y"); box.w = number(item, "w"); box.h = number(item, "h");
      if (box.x < 0 || box.y < 0 || box.w <= 0 || box.h <= 0 || box.x + box.w > 1 + 1e-9 || box.y + box.h > 1 + 1e-9)
        throw pluss::Error("A text box must lie inside the card");
      if (const auto* text = item.get("text")) box.text = text->text();
      if (const auto* align = item.get("align")) {
        box.align = align->text();
        if (box.align != "left" && box.align != "centre" && box.align != "right") throw pluss::Error("Align a text box left, centre or right");
      }
      if (const auto* valign = item.get("valign")) {
        box.valign = valign->text();
        if (box.valign != "top" && box.valign != "middle" && box.valign != "bottom") throw pluss::Error("Place a text box's text at the top, middle or bottom");
      }
      if (item.get("size")) box.size = number(item, "size");
      if (item.get("padding")) {
        box.padding = number(item, "padding");
        if (box.padding < 0 || box.padding > 0.5) throw pluss::Error("A text box's padding must be between 0 and 0.5 of the card");
      }
      if (item.get("weight")) box.weight = static_cast<int>(number(item, "weight"));
      if (const auto* ink = item.get("ink")) box.ink = ink->text();
      card.texts.push_back(std::move(box));
    }
  }
  // The box the user dragged the trend into: four shares of the card, which must fit inside it.
  if (const auto text = setting(settings, "kpiTrendBox", {}); !text.empty()) {
    std::array<double, 4> at{};
    std::istringstream parts(text);
    std::size_t count = 0;
    for (std::string item; std::getline(parts, item, ',');) {
      if (count == 4) throw pluss::Error("The trend box takes four numbers: left, top, width and height");
      try { at[count++] = std::stod(item); } catch (const std::exception&) { throw pluss::Error("The trend box takes four numbers: left, top, width and height"); }
    }
    if (count != 4 || at[0] < 0 || at[1] < 0 || at[2] <= 0 || at[3] <= 0 || at[0] + at[2] > 1 + 1e-9 || at[1] + at[3] > 1 + 1e-9)
      throw pluss::Error("The trend box must lie inside the card: left and top from 0, width and height above 0, and no further than 1");
    card.trend_at = at;
  }
  if (setting(settings, "kpiDisplay", "number") == "gauge") {
    card.gauge = true;
    const auto low = kpi::parse_target(setting(settings, "gaugeMin", "0")), high = kpi::parse_target(setting(settings, "gaugeMax", {}));
    card.gauge_min = low.value_or(0.0);
    card.gauge_max = high.value_or(std::max(value, card.target.value_or(value)) * EditorPolicy::gauge_headroom);
  }
  return kpi::svg(card);
}

constexpr PlotKind plot_kinds[] = {
  {EditorPolicy::default_plot_kind, "Column chart", "Bars", discrete, PlotOrder::Top, charts::Capabilities{charts::Dimensions::Planar, false, false, true, false, false, false, true}},
  {"horizontal", "Bar chart", "Bars", discrete, PlotOrder::Top, charts::Capabilities{charts::Dimensions::Planar, false, false, true, false, false, false, true}},
  {"line", "Line chart", "Lines", discrete, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true, false, false, false, true}},
  {"area", "Area chart", "Area", discrete, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true, false, false, false, true}},
  {"map", "Bubble map", "Map", discrete, PlotOrder::Top, charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, true}},
  {"waterfall", "Waterfall chart", "Bars", discrete, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true, false, false, false, true, false, false, false, false, false, false, false, false, true}},
  {"pie", "Pie chart", "Bars", discrete, PlotOrder::Top, charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, true, false, false, true}},
  {"scatter", "Scatter plot", "Markers", continuous, PlotOrder::Source},
  {"xy-line", "Line chart", "Lines", continuous, PlotOrder::ByX},
  {"xy-area", "Area chart", "Area", continuous, PlotOrder::ByX},
  {"step", "Step chart", "Lines", continuous, PlotOrder::ByX},
  {"regression", "Regression plot", "Markers", continuous, PlotOrder::Source},
  {"bubble", "Bubble chart", "Markers", bubble_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, false, false, false, false, true},
    "Draw a disc for each row, its area following a third column."},
  {"scatter3d", "3D scatter plot", "Markers", continuous, PlotOrder::Source, spatial_plot, "Plot one point per row."},
  {"line3d", "3D line chart", "Lines", continuous, PlotOrder::Source, spatial_plot, "Connect points in table order."},
  {"bar3d", "3D bar chart", "Bars", discrete3d, PlotOrder::Top, spatial_plot, "Sum a measure for each pair of text categories."},
  {"box", "Box plot", "Boxes", mixed, PlotOrder::Source},
  {"strip", "Strip plot", "Markers", mixed, PlotOrder::Source},
  {"violin", "Violin plot", "Area", mixed, PlotOrder::Source},
  {"histogram", "Histogram", "Bars", distribution, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true},
    "Count rows in equal-width bins."},
  {"density", "Density plot", "Lines", distribution, PlotOrder::Source, {}, "Smooth estimate of how values are spread."},
  {"ecdf", "Cumulative distribution", "Lines", distribution, PlotOrder::Source, {}, "Share of rows at or below each value."},
  {"rug", "Rug plot", "Markers", distribution, PlotOrder::Source, {}, "One short tick for every value."},
  {"point", "Point plot", "Markers", mixed, PlotOrder::Source},
  {"heatmap", "Heat map", "Cells", heat_family, PlotOrder::Top, {}, "Colour each pair of text categories by the sum of a measure."},
  {"stacked", "Stacked column chart", "Bars", stack_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true}, "Columns split into layers by a second category."},
  {"stackedpct", "100% stacked column chart", "Bars", stack_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true}, "Columns split into layers, each read as a share of its column."},
  {"stackedpcth", "100% stacked bar chart", "Bars", stack_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true}, "Bars split into layers, each read as a share of its bar."},
  {"ribbon", "Ribbon chart", "Area", stack_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true}, "Layers ranked in each column and joined from one column to the next."},
  {"ribbonpct", "Ribbon chart of shares", "Area", stack_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, false, true}, "A ribbon chart read as each layer's share of its column."},
  {"clustermap", "Cluster map", "Cells", heat_family, PlotOrder::Top, {}, "A heat map with similar rows and columns placed together."},
  {"kpi", "KPI card", "Card", kpi_family, PlotOrder::Source, charts::Capabilities{charts::Dimensions::Planar, false, true},
    "One headline number, compared with a target.", kpi_card},
  {"text", "Text card", "Card", text_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, true, false, false, false, false, false, false, false, false, false, true},
    "Words on the page: headings, paragraphs and bullet points.", text_card},
  {"picture", "Picture", "Card", picture_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, true, false, false, false, false, false, false, false, false, false, false, true, false, false, false},
    "A picture or an animated image.", picture_card},
  {"citation", "Citation", "Card", citation_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, true, false, false, false, false, false, false, false, false, false, false, false, true, false, false},
    "A source named on the page.", citation_card},
  {"bibliography", "Bibliography", "Card", bibliography_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, true, false, false, false, false, false, false, false, false, false, false, false, false, true, false},
    "The sources cited in the project.", bibliography_card},
  {"race", "Animated bar chart", "Bars", race_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, true},
    "Bars that change length and order as the animation steps through time.", nullptr, race_data},
  {"table", "Table", "Table", table_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, true},
    "Rows and columns of this page's table.", nullptr, nullptr, table_data},
  {"choices", "Parameter choices", "Choices", choices_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, true},
    "Choice parameters shown as buttons to press, such as which column a table lists.", nullptr, nullptr, choices_data},
  {"matrix", "Matrix", "Matrix", matrix_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, true},
    "One value for each pair of a row column and a column column.", nullptr, nullptr, matrix_data},
  {"tree", "Decomposition tree", "Tree", tree_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, false, true},
    "Open a number into its parts, one level at a time; the levels are the plot's drill levels.", nullptr, nullptr, tree_data},
  {"influencers", "Key influencers", "Influencers", influence_family, PlotOrder::Source,
    charts::Capabilities{charts::Dimensions::Planar, false, false, false, false, false, false, false, false, true},
    "The column values that raise or lower a number the most; the columns are the plot's drill levels.", nullptr, nullptr, influencers_data}
};

static_assert([] {
  for (const auto& kind : plot_kinds) {
    const int renderers = (kind.drawn() != nullptr) + (kind.card != nullptr) + (kind.race != nullptr) + (kind.data != nullptr);
    const auto* draws = kind.drawn();
    const bool grid_x = draws && draws->grid;
    if (renderers != 1 || kind.has_z() != ((draws && (draws->spatial || draws->grid)) || kind.race != nullptr || kind.family.depth_label.size() > 0) ||
        kind.family.single != ((draws && draws->values) || kind.card != nullptr) || kind.family.card != (kind.card != nullptr) ||
        ((draws && draws->categories) || grid_x || kind.race != nullptr || kind.data != nullptr) == kind.family.numeric_x ||
        kind.family.animated != (kind.race != nullptr) || kind.family.data != (kind.data != nullptr)) return false;
  }
  return true;
}(), "Each plot needs one renderer matching its family");

void validate_binding(const operations::Frame& frame, const std::string& group,
                      const std::string& measure, const std::string& z, const PlotKind& kind) {
  using Kind = pluss::table::ShelfKind;
  if (kind.family.bindless) return;
  kind.check_depth(z);
  if (kind.has_z() && frame.features(z).kind() != ((kind.family.depth_label.empty() ? kind.is_grid() : !kind.family.depth_numeric) ? Kind::Note : Kind::Series))
    throw pluss::Error(kind.depth_message());
  if (kind.family.single) {
    if (!kind.card && frame.features(measure).kind() != Kind::Series) throw pluss::Error("Choose a numeric column");
    return;
  }
  if (frame.features(group).kind() != (kind.family.numeric_x ? Kind::Series : Kind::Note) ||
      (frame.features(measure).kind() != Kind::Series && !kind.family.aggregate))
    throw pluss::Error(kind.family.numeric_x ? "Choose numeric X and Y columns" :
                                              "Choose a text category and a numeric value");
}

const PlotKind& plot_kind(std::string_view id) {
  for (const auto& kind : plot_kinds) if (kind.id == id) return kind;
  throw pluss::Error("Unknown chart type");
}

// Only the report adapter knows about pages. Flash receives ordinary columns.
std::string column_metadata(const operations::Frame* source) {
  std::string columns = "[", text_columns = "[", numeric_columns = "[", date_columns = "[", bool_columns = "[";
  if (source) {
    const auto& frame = *source;
    for (const auto& name : frame.features()) {
      const auto append = [&](std::string& list) {
        if (list.size() > 1) list += ',';
        list += json_string(name);
      };
      append(columns);
      const auto kind = frame.features(name).kind();
      if (kind == pluss::table::ShelfKind::Note) append(text_columns);
      if (kind == pluss::table::ShelfKind::Timeline) append(date_columns);
      if (kind == pluss::table::ShelfKind::Series) {
        append(numeric_columns);
        if (frame.features(name).as_series().scalar_type() == pluss::codem::ScalarType::Bool)
          append(bool_columns);
      }
    }
  }
  columns += ']';
  text_columns += ']';
  numeric_columns += ']';
  date_columns += ']';
  bool_columns += ']';
  return "\"columns\":" + columns + ",\"textColumns\":" + text_columns +
         ",\"numericColumns\":" + numeric_columns +
         ",\"dateColumns\":" + date_columns + ",\"booleanColumns\":" + bool_columns;
}

// The totals every summary reports, formatted the way the column is.
std::string summary_stats(const operations::Frame& frame, const std::string& measure, const NumberFormat& format, double factor = 1.0, bool ratio = false) {
  const auto values = frame.features(measure);
  if (values.kind() != pluss::table::ShelfKind::Series || ratio)   // a counted text column, or a ratio, has no total or average of its own
    return ",\"rows\":" + std::to_string(frame.ncases()) + ",\"formatted\":false}";
  // An average is what one row holds, so it keeps the column's symbols and decimals but not its scale: a mean of 1,013 is not 0.00M.
  auto average = format;
  average.scale = "none";
  return ",\"rows\":" + std::to_string(frame.ncases()) +
         ",\"formatted\":" + (format.style == "general" ? "false" : "true") +
         ",\"total\":" + json_string(format_number_text(std::to_string(values.sum().to_dbl() * factor), format)) +
         ",\"average\":" + json_string(format_number_text(std::to_string(values.mean().to_dbl() * factor), average)) + "}";
}

// Axes held fixed while a chart animates, so only the data moves between frames.
struct AxisLimits { std::optional<pluss::pl::Range1d> x, y, z; };

// A breakdown opens into the drill levels of its plot; the drawing reads them from the settings, joined by the list separator.
template <class Plot>
void carry_levels(charts::Settings& settings, const Plot& visual) {
  if (visual.levels.empty()) return;
  std::string joined;
  for (const auto& level : visual.levels) joined += (joined.empty() ? "" : std::string(1, EditorPolicy::list_separator)) + level;
  settings["levels"] = std::move(joined);
}

std::string report_summary(const operations::Frame& frame, const std::string& group,
                           const std::string& measure, const std::string& z, const NumberFormat& format, std::string_view colour,
                           const PlotKind& kind, const charts::Settings& settings, const FormatOf& format_of,
                           const AxisLimits* fixed = nullptr, std::string* picture = nullptr,
                           const operations::Frame* earlier = nullptr);

// One picture per value of the time column, drawn on axes that cover every frame. The first frame goes through the
// ordinary path, so the title, totals and layout stay the same as for a still chart.
std::string animate_frames(const operations::Frame& frame, const std::string& group, const std::string& measure,
                           const std::string& z, const NumberFormat& format, std::string_view colour,
                           const PlotKind& kind, charts::Settings settings, const FormatOf& format_of) {
  const auto by = settings.at("animateBy");
  settings.erase("animateBy");
  if (!kind.on_axes() || kind.is_values() || kind.id == "pie")
    throw pluss::Error("Animate works on charts with axes, not on pies or distributions");
  if (std::find(frame.features().begin(), frame.features().end(), by) == frame.features().end())
    throw pluss::Error("Unknown column: " + by);
  if (frame.features(by).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("Animate by a numeric column");
  if (by == group || by == measure || (kind.has_z() && by == z)) throw pluss::Error("Choose a column different from the plotted ones");
  const auto stamps = frame.features(by).as_series().items<double>();
  const std::set<double> times(stamps.begin(), stamps.end());
  if (times.size() < 2) throw pluss::Error("The column has fewer than two values to animate");
  if (times.size() > EditorPolicy::animate_max_frames)
    throw pluss::Error("The column has " + std::to_string(times.size()) + " values; filter the page to at most " +
                       std::to_string(EditorPolicy::animate_max_frames));
  const auto span = [](const pluss::Series& values, bool from_zero) {
    double low = values.min().item<double>(), high = values.max().item<double>();
    if (from_zero) { low = std::min(low, 0.0); high = std::max(high, 0.0); }
    const double pad = (high - low) * EditorPolicy::animate_pad;
    return pluss::pl::Range1d{low - (from_zero && low == 0.0 ? 0.0 : pad), high + pad};
  };
  AxisLimits fixed;
  if (kind.is_grid()) {
    // 3D bars: the height axis must hold the tallest bar of any frame.
    const auto sums = frame.group().by({group, z, by}).sum(measure);
    fixed.z = span(sums.features(sums.features().back()).as_series(), true);
  } else if (kind.is_spatial()) {
    fixed.x = span(frame.features(group).as_series(), false);
    fixed.y = span(frame.features(measure).as_series(), false);
    fixed.z = span(frame.features(z).as_series(), false);
  } else if (kind.family.aggregate) {
    const auto sums = frame.group().by({group, by}).sum(measure);
    const auto range = span(sums.features(sums.features().back()).as_series(), true);
    (kind.id == "horizontal" ? fixed.x : fixed.y) = range;
  } else {
    fixed.x = span(frame.features(group).as_series(), false);
    fixed.y = span(frame.features(measure).as_series(), false);
  }
  std::string frames, stamps_json, first;
  for (const double stamp : times) {
    // Bars keep their places: a category absent from this frame stays, at zero. Points just leave the chart.
    const auto at = kind.family.aggregate || kind.is_grid()
      ? frame.assign(measure, frame.features(measure).put(frame.features(by).ne(stamp), 0.0))
      : frame.filter(frame.features(by).eq(stamp));
    std::string picture;
    auto text = report_summary(at, group, measure, z, format, colour, kind, settings, format_of, &fixed, &picture);
    if (first.empty()) first = std::move(text);
    std::ostringstream label;
    label << std::setprecision(12) << stamp;
    frames += (frames.empty() ? "" : ",") + json_string(picture);
    stamps_json += (stamps_json.empty() ? "" : ",") + json_string(label.str());
  }
  first.pop_back();
  return first + ",\"frames\":[" + frames + "],\"times\":[" + stamps_json + "],\"stepMs\":" +
         std::to_string(EditorPolicy::race_step_ms) + "}";
}

std::string report_summary(const operations::Frame& frame, const std::string& group,
                           const std::string& measure, const std::string& z, const NumberFormat& format, std::string_view colour,
                           const PlotKind& kind, const charts::Settings& settings, const FormatOf& format_of,
                           const AxisLimits* fixed, std::string* picture, const operations::Frame* earlier) {
  // Written text reads no column of the table.
  if (kind.family.bindless && kind.card) return "{\"svg\":" + json_string(kind.card(pluss::series::full({1}, 0.0, pluss::ScalarType::Float64), format, settings)) + ",\"card\":true,\"caption\":" + json_string(kind.family.label) + ",\"rows\":" + std::to_string(frame.ncases()) + "}";
  if (setting(settings, "kpiMeasureValue", {}).empty()) validate_binding(frame, group, measure, z, kind);   // a card read from another table has no such column here
  if (!fixed && settings.contains("animateBy") && !settings.at("animateBy").empty())
    return animate_frames(frame, group, measure, z, format, colour, kind, settings, format_of);
  if (kind.data) return kind.data(frame, group, measure, z, format_of, settings);
  if (kind.card) {
    // Any column can be counted; only a numeric column can be summed, averaged and the like.
    const bool apart = !setting(settings, "kpiMeasureValue", {}).empty();   // the value is read from another table, narrowed by the page
    const auto column = frame.features(apart ? frame.features().front() : measure);
    // A text column is counted by its distinct values unless the visual says otherwise.
    auto aggregate = setting(settings, "kpiAggregate", apart || column.kind() == pluss::table::ShelfKind::Series ? "sum" : "distinct");
    const bool counted = !apart && (aggregate == "distinct" || (column.kind() != pluss::table::ShelfKind::Series && aggregate == "count"));
    if (!apart && column.kind() != pluss::table::ShelfKind::Series && !counted)
      throw pluss::Error("Choose a numeric column, or count the values of this one");
    if (!frame.ncases()) throw pluss::Error("No rows available for this page");
    // A missing cell (NULL) takes no part in a statistic, like a cell that is not a number.
    const auto statistic = [&](const pluss::table::Shelf& values) { return aggregate_of(values.dropinvalid().as_series(), aggregate); };
    // A card can name the leader instead of giving a number: the value of one column whose rows give the largest statistic of the measure.
    if (const auto leader = setting(settings, "kpiTop", {}); !leader.empty()) {
      const auto summary = operations::apply(frame, "group_summary", {leader, measure, aggregate});
      const auto names = flash::detail::note_values(summary.features(summary.features()[0]).as_note());
      const auto amounts = summary.features(summary.features().back()).as_series().items<double>();
      if (names.empty()) throw pluss::Error("No rows available for this page");
      auto card_settings = settings;
      card_settings["kpiText"] = names[static_cast<std::size_t>(std::max_element(amounts.begin(), amounts.end()) - amounts.begin())];
      const auto values = pluss::series::full({1}, 0.0, pluss::ScalarType::Float64);
      return "{\"svg\":" + json_string(kind.card(values, format, card_settings)) + ",\"card\":true" +
             ",\"caption\":" + json_string("Leading " + leader.substr(leader.rfind('.') == std::string::npos ? 0 : leader.rfind('.') + 1) + " by " + aggregate + " of " + measure) + ",\"rows\":" + std::to_string(frame.ncases()) + "}";
    }
    const auto divide = setting(settings, "kpiDivideBy", {});
    const auto formula = setting(settings, "kpiFormula", {});   // a formula over column totals replaces the column, the divisor and the factor
    const auto factor = number_setting(settings, "kpiScale", 1.0);
    // The headline of some rows: the statistic of the column, over the statistic of the divisor when there is one, times the factor.
    const auto headline_of = [&](const operations::Frame& rows) {
      if (!rows.ncases()) return std::numeric_limits<double>::quiet_NaN();
      auto value = !formula.empty() ? formula_total(rows, formula)
                 : apart ? std::strtod(setting(settings, "kpiMeasureValue", {}).c_str(), nullptr)
                         : counted ? (aggregate == "distinct" ? rows.features(measure).ndistinct().to_dbl() : rows.features(measure).count().to_dbl())
                                   : statistic(rows.features(measure));
      if (const auto fixed = setting(settings, "kpiDivideValue", {}); !fixed.empty()) {
        value /= std::strtod(fixed.c_str(), nullptr);   // the divisor is read from another table, where the page has already narrowed it
      } else if (!divide.empty() && formula.empty()) {   // a formula already holds the division
        if (rows.features(divide).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("Divide by a numeric column");
        value /= statistic(rows.features(divide));
      }
      return value * factor;
    };
    auto card_settings = settings;
    card_settings["kpiAggregate"] = "sum";
    double shown = 0;
    const auto period = setting(settings, "kpiPeriod", {});
    if (setting(settings, "kpiCompare", "target") == "previous" && !period.empty()) {
      // The period the page picks (else the latest one in the rows) against the one before it. A period is a number or a text; text periods sort by their characters.
      const auto chosen = setting(settings, "periodChosen", {});
      const auto at = frame.features(period);
      const bool numeric = at.kind() == pluss::table::ShelfKind::Series;
      std::set<std::string> texts;
      std::set<double> numbers;
      if (numeric) { const auto stamps = at.as_series().items<double>(); numbers.insert(stamps.begin(), stamps.end()); }
      else for (auto& value : flash::detail::note_values(at.as_note())) texts.insert(std::move(value));
      const auto pick = [&](const auto& periods, const auto& limit) {   // the two last periods up to the limit
        std::vector<typename std::remove_cvref_t<decltype(periods)>::value_type> kept;
        for (const auto& value : periods) if (chosen.empty() || value <= limit) kept.push_back(value);
        return kept;
      };
      const auto compare = [&](const auto& kept) {
        if (kept.size() < 2) { shown = headline_of(chosen.empty() || kept.empty() ? frame : frame.filter(at.eq(kept.back()))); return; }
        const auto latest = kept[kept.size() - 1], before = kept[kept.size() - 2];
        shown = headline_of(frame.filter(at.eq(latest)));
        card_settings["kpiTarget"] = std::to_string(headline_of(frame.filter(at.eq(before))));
        if (setting(settings, "kpiTrend", "false") == "true") {
          std::ostringstream values;
          values << std::setprecision(17);
          for (std::size_t i = 0; i < kept.size(); ++i) {
            const auto value = headline_of(frame.filter(at.eq(kept[i])));
            if (std::isfinite(value)) values << (values.tellp() > 0 ? "," : "") << value;
          }
          card_settings["kpiTrendValues"] = values.str();
        }
        std::ostringstream label;
        label << " in " << std::setprecision(12) << before;
        card_settings["kpiReference"] = label.str();
      };
      if (numeric) compare(pick(numbers, chosen.empty() ? 0.0 : std::stod(chosen)));
      else compare(pick(texts, chosen));
    } else {
      shown = headline_of(frame);
      // The benchmark can be another column's statistic over the rows the page shows, so it follows every filter, as the headline does.
      if (setting(settings, "kpiCompare", "target") == "column" && !setting(settings, "kpiBenchmarkFormula", {}).empty()) {
        card_settings["kpiTarget"] = std::to_string(formula_total(frame, setting(settings, "kpiBenchmarkFormula", {})));
      } else if (setting(settings, "kpiCompare", "target") == "column") {
        const auto other = setting(settings, "kpiBenchmarkColumn", {}), over = setting(settings, "kpiBenchmarkDivideBy", {});
        if (other.empty()) throw pluss::Error("Choose the benchmark column");
        for (const auto& name : {other, over})
          if (!name.empty() && frame.features(name).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("The benchmark reads numeric columns");
        auto benchmark = statistic(frame.features(other));
        if (!over.empty()) benchmark /= statistic(frame.features(over));
        card_settings["kpiTarget"] = std::to_string(benchmark * factor);
      }
    }
    // The trend can follow any comparison: the headline of each period of the rows, in order, when the previous-period branch has not written it.
    if (setting(settings, "kpiTrend", "false") == "true" && !period.empty() && !card_settings.contains("kpiTrendValues")) {
      const auto at = frame.features(period);
      const auto series = [&](const auto& periods) {
        std::ostringstream values;
        values << std::setprecision(17);
        for (const auto& each : periods) {
          const auto value = headline_of(frame.filter(at.eq(each)));
          if (std::isfinite(value)) values << (values.tellp() > 0 ? "," : "") << value;
        }
        card_settings["kpiTrendValues"] = values.str();
      };
      if (at.kind() == pluss::table::ShelfKind::Series) {
        const auto stamps = at.as_series().items<double>();
        series(std::set<double>(stamps.begin(), stamps.end()));
      } else {
        auto names = flash::detail::note_values(at.as_note());
        series(std::set<std::string>(names.begin(), names.end()));
      }
    }
    const auto values = pluss::series::full({1}, shown, pluss::ScalarType::Float64);
    aggregate.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(aggregate.front())));
    return "{\"svg\":" + json_string(kind.card(values, format, card_settings)) + ",\"card\":true" +
           ",\"caption\":" + json_string((aggregate == "Distinct" ? "Distinct values of " : aggregate + " of ") + measure) +
           (counted || apart ? ",\"rows\":" + std::to_string(frame.ncases()) + "}" : summary_stats(frame, measure, format));
  }
  if (kind.race) {
    return "{\"race\":" + kind.race(frame, group, measure, z) + ",\"animated\":true" +
           ",\"format\":" + format_json(format) + ",\"stepMs\":" + std::to_string(EditorPolicy::race_step_ms) + ",\"caption\":" + json_string(measure + " by " + group) +
           summary_stats(frame, measure, format);
  }
  // A statistic of a column for each category. A date category, which the grouping writes as ISO text, is shown in its natural
  // form (the month for monthly dates, the day otherwise), and a category whose values are all missing has no sum, rather than a sum of zero.
  const auto grouped = [&](const std::string& column, const std::string& statistic, const operations::Frame* from = nullptr) {
    const auto& rows = from ? *from : frame;
    auto table = operations::apply(rows, "group_summary", {group, column, statistic});
    const auto names = std::vector<std::string>(table.features().begin(), table.features().end());   // a copy: the table is reassigned below
    const auto category = names.front();
    if (table.features(category).kind() == pluss::table::ShelfKind::Note) {
      constexpr std::string_view midnight_utc = "T00:00:00.000000000+00:00";
      std::vector<std::string> labels;
      const auto keys = table.features(category).as_note();
      for (const std::string_view label : keys.vector()) {
        labels.emplace_back(label.substr(0, label.size() >= midnight_utc.size() && label.ends_with(midnight_utc) ? label.size() - midnight_utc.size() : label.size()));
      }
      const bool dates = std::all_of(labels.begin(), labels.end(), [](const std::string& day) { return day.size() == 10 && day[4] == '-' && day[7] == '-'; });
      const bool monthly = dates && std::all_of(labels.begin(), labels.end(), [](const std::string& day) { return day.ends_with("-01"); });
      if (monthly) for (auto& label : labels) label.resize(7);
      if (dates) table = table.assign(category, pluss::table::Shelf(pluss::make_note(labels)));
    }
    if (statistic == "sum" && rows.features(column).kind() == pluss::table::ShelfKind::Series) {
      const auto present = operations::apply(rows, "group_summary", {group, column, "count"});
      const auto counts = present.features(present.features().back()).as_series().to(pluss::ScalarType::Float64).items<double>();
      auto amounts = table.features(names.back()).as_series().to(pluss::ScalarType::Float64).items<double>();
      for (std::size_t i = 0; i < amounts.size() && i < counts.size(); ++i)
        if (counts[i] == 0.0) amounts[i] = std::numeric_limits<double>::quiet_NaN();
      table = table.assign(names.back(), pluss::table::Shelf(pluss::make_series(amounts, {static_cast<std::int64_t>(amounts.size())})));
    }
    return table;
  };
  const auto summary = [&] {
    // A waterfall or a pie whose parts are columns: each ticked column is one bar or slice, the total of the column, and a column marked as
    // falling is taken away. The last bar stands on zero, so a margin, an expense and the profit that remains read as three bars.
    if (const auto steps = setting(settings, kind.id == "pie" ? "sliceColumns" : "stepColumns", {}); (kind.id == "waterfall" || kind.id == "pie") && !steps.empty()) {
      const auto names = operations::split_list(steps), falls = operations::split_list(setting(settings, "stepFalls", {}));
      std::vector<std::string> labels;
      std::vector<double> amounts;
      const auto available = frame.features();
      for (const auto& name : names) {
        if (std::find(available.begin(), available.end(), name) == available.end()) throw pluss::Error("Unknown column " + name);
        if (frame.features(name).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("A step needs a number column");
        double total = 0.0;
        for (const double value : frame.features(name).as_series().to(pluss::ScalarType::Float64).items<double>()) if (std::isfinite(value)) total += value;
        labels.push_back(name);
        amounts.push_back(std::find(falls.begin(), falls.end(), name) == falls.end() ? total : -total);
      }
      return operations::Frame({{"Step", pluss::table::Shelf(pluss::make_note(labels))},
                    {"Amount", pluss::table::Shelf(pluss::make_series(amounts, {static_cast<std::int64_t>(amounts.size())}))}});
    }
    if (kind.is_grid()) {
      if (z == group) throw pluss::Error("Choose different category columns");
      const auto cells = frame.group().by({group, z}).sum(measure);
      // One bar for everything: the layers are summed over all the categories and stand in a single bar named for the measure.
      if (kind.id.rfind("stacked", 0) == 0 && setting(settings, "oneBar", "false") == "true") {
        const auto layers = frame.group().by({z}).sum(measure);
        const std::vector<std::string> bar(static_cast<std::size_t>(layers.ncases()), measure);
        return operations::Frame({{group, pluss::table::Shelf(pluss::make_note(bar))},
                                  {z, layers.features(layers.features().front())},
                                  {measure, layers.features(layers.features().back())}});
      }
      return cells;
    }
    if (kind.family.aggregate) {   // a text column is counted by its distinct values unless the visual says otherwise
      const auto statistic = setting(settings, "aggregate", frame.features(measure).kind() == pluss::table::ShelfKind::Series ? "sum" : "distinct");
      auto table = grouped(measure, statistic);
      const auto divide = setting(settings, "divideBy", {});
      const auto factor = number_setting(settings, "scale", 1.0);
      if (!divide.empty() || factor != 1.0) {
        // A ratio of the two statistics for each category, then the factor.
        const auto last = table.features().back();
        auto amounts = table.features(last).as_series();
        if (!divide.empty()) {
          const auto other = operations::apply(frame, "group_summary", {group, divide, statistic});
          amounts = amounts / other.features(other.features().back()).as_series();
        }
        if (factor != 1.0) amounts = amounts * factor;
        table = table.assign(last, amounts);
      }
      return table;
    }
    // One point for each value of a column: the X, Y and size columns are summed over its rows, and an X or Y that is divided by
    // another column is the ratio of the two sums, so a market is one disc at its margin and its profit rate.
    if (const auto each = setting(settings, "pointGroup", {}); !each.empty() && (kind.is_numeric() || kind.is_spatial()) && !kind.drawn()->three_d) {
      if (each == group || each == measure || each == z) throw pluss::Error("Choose a column other than the plotted ones to make one point for each");
      const auto total = [&](const std::string& column, const std::string& by) {
        const auto sums = [&](const std::string& name) {
          const auto table = operations::apply(frame, "group_summary", {each, name, "sum"});
          return table.features(table.features().back()).as_series().to(pluss::ScalarType::Float64);
        };
        return by.empty() ? sums(column) : sums(column) / sums(by);
      };
      const auto first = operations::apply(frame, "group_summary", {each, measure, "sum"});
      auto table = first.features({first.features().front()});
      table = table.assign(group, total(group, setting(settings, "pointXBy", {})));
      if (measure != group) table = table.assign(measure, total(measure, setting(settings, "pointYBy", {})));
      if (kind.has_z() && z != group && z != measure) table = table.assign(z, total(z, {}));
      return table;
    }
    std::vector<std::string> columns{group};
    if (measure != group) columns.push_back(measure);
    if (kind.has_z() && z != group && z != measure) columns.push_back(z);
    auto points = frame.features(columns);
    if (kind.order == PlotOrder::ByX) return operations::apply(points, "sort", {group, "Ascending", "Last"});
    return points;
  }();
  if (!summary.ncases()) throw pluss::Error("No rows available for this page");
  const auto& names = summary.features();
  const auto& key = kind.family.aggregate ? names.front() : group;
  const auto& amount = kind.family.aggregate ? names.back() : measure;
  // A ranked plot keeps the categories the visual asks for (twenty unless it asks for more); a plot in source order, such as a
  // line over months, keeps every point up to the drawing bound, since the first few would misrepresent it.
  const auto asked = kind.family.aggregate ? setting(settings, "limit", "") : std::string();
  const auto limit = !kind.family.aggregate || kind.order == PlotOrder::Source ? EditorPolicy::plot_rows
                   : std::max<std::int64_t>(EditorPolicy::preview_rows, asked.empty() ? 0 : std::stoll(asked));
  const bool top = kind.order == PlotOrder::Top;
  // A distribution of a truncated column would mislead, and its drawing size does not depend on the row count.
  const auto cut = kind.family.single || summary.ncases() <= limit
    ? summary : (top ? summary.top(amount, limit) : summary.slice(0, limit));
  // The order of the categories: as the data gives them, by name, or by value.
  const auto order = kind.family.aggregate ? setting(settings, "order", "data") : std::string("data");
  const auto ordered = order == "name" ? operations::apply(cut, "sort", {key, "Ascending", "Last"})
                     : order == "largest" ? operations::apply(cut, "sort", {amount, "Descending", "Last"})
                     : order == "smallest" ? operations::apply(cut, "sort", {amount, "Ascending", "Last"}) : cut;
  // Only the first categories, in that order, when the visual asks for a number of them.
  const auto first = kind.family.aggregate ? setting(settings, "limit", "") : std::string();
  const auto shown = !first.empty() && static_cast<std::int64_t>(std::stoll(first)) < ordered.ncases()
                   ? ordered.slice(0, static_cast<std::size_t>(std::stoll(first))) : ordered;
  // What the picture needs, by the plot's kind; the drawing itself is shared with the browser's copy of the engine.
  picture::PlotInput input;
  input.kind = std::string(kind.id);
  input.colour = std::string(colour);
  input.group = group;
  input.measure = measure;
  input.z = z;
  input.settings = settings;
  input.format = format;
  const auto numbers = [](const pluss::table::Shelf& column) { return column.as_series().to(pluss::ScalarType::Float64).items<double>(); };
  input.y = numbers(shown.features(amount));
  if (!kind.is_values()) {
    if (kind.is_grid()) {
      input.labels = flash::detail::note_values(shown.features(names.front()).as_note());
      input.depth = flash::detail::note_values(shown.features(names[1]).as_note());
    } else if (kind.is_spatial()) {
      input.x = numbers(shown.features(key));
      input.third = numbers(shown.features(z));
    } else if (kind.is_numeric()) {
      input.x = numbers(shown.features(key));
    } else {
      input.labels = flash::detail::note_values(shown.features(key).as_note());
    }
  }
  // A band between two columns and a line to compare with, drawn behind and beside the line: each is the same statistic of its
  // column for the same categories, so a forecast with its limits, or a target, sits on the actual values.
  // The values of a table of categories, in the order of the categories drawn; a category it lacks has no value. Dates match by
  // their month and day when that is enough to tell the drawn categories apart, so the same month of another year lines up.
  const auto aligned = [&](const operations::Frame& table) {
    std::vector<double> values;
    const auto categories = table.features(table.features().front()).as_note();   // kept alive while its views are read
    const auto names = categories.vector();
    const auto amounts = table.features(table.features().back()).as_series().to(pluss::ScalarType::Float64).items<double>();
    // A date reads as a year, a dash and the month (and day): the year is what differs between periods.
    const auto is_date = [](const std::string& text) {
      return text.size() >= 7 && text[4] == '-' && std::all_of(text.begin(), text.begin() + 4, [](unsigned char c) { return std::isdigit(c) != 0; });
    };
    const auto calendar = [&](const std::string& text) { return is_date(text) ? text.substr(5) : text; };
    std::set<std::string> distinct;
    for (const auto& name : input.labels) distinct.insert(calendar(name));
    const bool by_calendar = !input.labels.empty() && distinct.size() == input.labels.size() &&
                             std::all_of(input.labels.begin(), input.labels.end(), is_date);
    const auto key_of = [&](const std::string& text) { return by_calendar ? calendar(text) : text; };
    std::map<std::string, double> by_key;
    for (std::size_t i = 0; i < names.size(); ++i) by_key.emplace(key_of(std::string(names[i])), amounts[i]);
    for (const auto& name : input.labels) {
      const auto found = by_key.find(key_of(name));
      values.push_back(found == by_key.end() ? std::numeric_limits<double>::quiet_NaN() : found->second);
    }
    return values;
  };
  const auto overlay = [&](const std::string& column) {
    if (column.empty() || !kind.family.aggregate || kind.id != "line") return std::vector<double>{};
    if (const auto all = frame.features(); std::find(all.begin(), all.end(), column) == all.end()) throw pluss::Error("The column " + column + " is not in this table");
    return aligned(grouped(column, setting(settings, "aggregate", "sum")));
  };
  input.low = overlay(setting(settings, "bandLow", {}));
  input.high = overlay(setting(settings, "bandHigh", {}));
  input.compare = overlay(setting(settings, "compareWith", {}));
  // More measures over the same categories, each named for its column.
  if (const auto more = setting(settings, "lineMeasures", {}); !more.empty() && kind.id == "line") {
    for (const auto& column : operations::split_list(more))
      if (!column.empty() && column != measure) input.lines.emplace_back(column, overlay(column));
  }
  // Each line read as a share of another column's total in the same category, in percent: a margin, or a profit, of the sales.
  if (const auto by = setting(settings, "lineBy", {}); !by.empty() && kind.id == "line") {
    const auto totals = overlay(by);
    const auto share = [&](std::vector<double>& values) {
      for (std::size_t i = 0; i < values.size() && i < totals.size(); ++i)
        values[i] = std::isfinite(totals[i]) && totals[i] != 0.0 ? values[i] / totals[i] : std::numeric_limits<double>::quiet_NaN();
    };
    share(input.y);
    share(input.compare);
    for (auto& line : input.lines) share(line.second);
  }
  // The same number for the period before the current one, drawn as a line over the same categories.
  if (earlier && kind.family.aggregate && (kind.id == "line" || kind.id == "area")) {
    input.compare = aligned(grouped(measure, setting(settings, "aggregate", "sum"), earlier));
    const auto factor = number_setting(settings, "scale", 1.0);
    for (auto& value : input.compare) value *= factor;
    input.compare_label = setting(settings, "compareName", "Previous");
  }
  // Date categories written as month names, once the period before has been lined up by their month.
  if (const auto style = setting(settings, "dateLabels", {}); !style.empty() && style != "stored") {
    static constexpr std::string_view months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    for (auto& label : input.labels) {
      const bool date = label.size() >= 7 && label[4] == '-' && std::isdigit(static_cast<unsigned char>(label[5])) && std::isdigit(static_cast<unsigned char>(label[6]));
      if (!date) continue;
      const int month = std::stoi(label.substr(5, 2));
      if (month < 1 || month > 12) continue;
      const std::string name(months[month - 1]);
      label = style == "month and short year" ? name + ' ' + label.substr(2, 2) : style == "month and year" ? name + ' ' + label.substr(0, 4) : name;
    }
  }
  if (fixed) { input.fixed_x = fixed->x; input.fixed_y = fixed->y; input.fixed_z = fixed->z; }
  const auto svg = picture::draw_picture(input);
  if (picture) *picture = svg;
  // The category behind each drawn mark, in drawing order, so a click on a mark can name the rows it stands for.
  std::string keys;
  if (kind.family.aggregate && shown.features(key).kind() == pluss::table::ShelfKind::Note) {
    keys = ",\"keys\":[";
    bool first = true;
    for (const std::string_view value : shown.features(key).as_note().vector()) {
      if (!first) keys += ',';
      first = false;
      keys += json_string(value);
    }
    keys += "],\"keyColumn\":" + json_string(key);
  }
  return "{\"svg\":" + json_string(svg) + keys +
         ",\"categories\":" + std::to_string(summary.ncases()) +
         ",\"unit\":" + json_string(kind.family.aggregate ? "categories" : "rows") +
         ",\"shown\":" + std::to_string(shown.ncases()) +
         ",\"window\":" + json_string(top ? "Top" : "First") +
         summary_stats(frame, measure, format, kind.family.aggregate ? number_setting(settings, "scale", 1.0) : 1.0, kind.family.aggregate && !setting(settings, "divideBy", {}).empty());
}
} // namespace

void Project::Visual::resize(std::size_t columns, std::size_t rem) {
  if (columns < EditorPolicy::min_plot_columns || columns > EditorPolicy::canvas_columns ||
      (rem && (rem < EditorPolicy::min_plot_height || rem > EditorPolicy::max_plot_height)))
    throw pluss::Error("Invalid plot size");
  width = columns;
  height = rem;
}

void Project::ReportPage::validate_layout(std::size_t across, std::size_t down) const {
  if (!across && !down) return;
  if (!across || !down || across > EditorPolicy::max_visuals / down)
    throw pluss::Error("Invalid page dimensions");
  if (across * down < occupied()) throw pluss::Error("Choose enough cells for all plots");
}

// Cell numbers are one-based in row order. Zero denotes flexible layout.
std::size_t Project::ReportPage::free_cell(std::size_t requested) const {
  if (!columns && !requested) return 0;
  const auto capacity = columns * rows;
  const auto taken = [&](std::size_t id) {
    return std::any_of(visuals.begin(), visuals.end(), [id](const Visual& v) { return v.cell == id; }) ||
           std::any_of(cards.begin(), cards.end(), [id](const CardGrid& g) { return g.parent.empty() && g.cell == id; }) || covers(id);
  };
  if (requested > capacity || (requested && taken(requested))) throw pluss::Error("Unavailable plot cell");
  if (requested) return requested;
  for (std::size_t i = 1; i <= capacity; ++i) if (!taken(i)) return i;
  throw pluss::Error("Choose a larger layout first");
}

void Project::ReportPage::order_cells(std::size_t active) {
  std::stable_sort(visuals.begin(), visuals.end(), [](const Visual& a, const Visual& b) { return a.cell < b.cell; });
  for (std::size_t i = visuals.size(); i-- > 0;) if (visuals[i].cell == active) selected = i;
  settle_cards();
}

std::size_t Project::ReportPage::occupied() const {
  return static_cast<std::size_t>(std::count_if(visuals.begin(), visuals.end(), [](const Visual& v) { return v.card.empty(); })) +
         static_cast<std::size_t>(std::count_if(cards.begin(), cards.end(), [](const CardGrid& g) { return g.parent.empty(); }));
}

// Every plot on its own and every card, with the cell it starts in and how many cells it covers.
namespace {
struct Occupant { const void* who; std::size_t cell, across, down; };
}
template <class Page>
static std::vector<Occupant> occupants_of(const Page& page) {
  std::vector<Occupant> all;
  for (const auto& v : page.visuals) if (v.card.empty()) all.push_back({&v, v.cell, v.merge_across, v.merge_down});
  for (const auto& g : page.cards) if (g.parent.empty()) all.push_back({&g, g.cell, g.merge_across, g.merge_down});
  return all;
}

bool Project::ReportPage::covers(std::size_t cell) const {
  if (!columns) return false;
  const auto row = (cell - 1) / columns, column = (cell - 1) % columns;
  for (const auto& o : occupants_of(*this)) {
    if (!o.cell) continue;
    const auto top = (o.cell - 1) / columns, left = (o.cell - 1) % columns;
    if (row >= top && row < top + o.down && column >= left && column < left + o.across) return true;
  }
  return false;
}

void Project::ReportPage::check_merge(std::size_t first, std::size_t across, std::size_t down, const void* self) const {
  if (!columns) throw pluss::Error("Merging cells needs a layout of rows and columns");
  if (!first || !across || !down) throw pluss::Error("Choose a cell and how many cells to cover");
  const auto row = (first - 1) / columns, column = (first - 1) % columns;
  if (column + across > columns || row + down > rows) throw pluss::Error("The merged cells would reach outside the layout");
  for (const auto& o : occupants_of(*this)) {
    if (o.who == self || !o.cell) continue;
    const auto top = (o.cell - 1) / columns, left = (o.cell - 1) % columns;
    if (column < left + o.across && left < column + across && row < top + o.down && top < row + down)
      throw pluss::Error("The merged cells would cover another plot or card");
  }
}

void Project::ReportPage::swap_cells(std::size_t from, std::size_t to) {
  // A merged plot or card keeps its block; set it back to one cell before it moves, and move only into cells nothing covers.
  for (const auto& o : occupants_of(*this))
    if ((o.cell == from || o.cell == to) && (o.across > 1 || o.down > 1)) throw pluss::Error("Set the merged cell back to one cell before moving it");
  for (const auto cell : {from, to}) {
    if (!covers(cell)) continue;
    const auto held = std::any_of(visuals.begin(), visuals.end(), [&](const Visual& v) { return v.card.empty() && v.cell == cell; }) ||
                      std::any_of(cards.begin(), cards.end(), [&](const CardGrid& g) { return g.parent.empty() && g.cell == cell; });
    if (!held) throw pluss::Error("That cell is covered by a merged cell");
  }
  const auto swap = [&](std::size_t& cell) { if (cell == from) cell = to; else if (cell == to) cell = from; };
  for (auto& v : visuals) swap(v.cell);
  for (auto& g : cards) swap(g.cell);
}

bool Project::ReportPage::card_has_room(const CardGrid& grid, const Visual& candidate, const Visual* skip) const {
  if (!candidate.slot || !candidate.across || !candidate.down) return false;
  const auto row = (candidate.slot - 1) / grid.columns, column = (candidate.slot - 1) % grid.columns;
  if (row + candidate.down > grid.rows || column + candidate.across > grid.columns) return false;
  for (const auto& other : visuals) {
    if (&other == skip || other.card != grid.name) continue;
    const auto other_row = (other.slot - 1) / grid.columns, other_column = (other.slot - 1) % grid.columns;
    if (column < other_column + other.across && other_column < column + candidate.across &&
        row < other_row + other.down && other_row < row + candidate.down) return false;
  }
  for (const auto& inner : cards) {   // a card inside this one holds its cell
    if (inner.parent != grid.name) continue;
    const auto inner_row = (inner.slot - 1) / grid.columns, inner_column = (inner.slot - 1) % grid.columns;
    if (column <= inner_column && inner_column < column + candidate.across && row <= inner_row && inner_row < row + candidate.down) return false;
  }
  return true;
}

void Project::plot_layout(std::size_t index, std::size_t columns, std::size_t rows) {
  auto& page = pages_.at(active_page_);
  if (index != active_page_ || page.locked) throw pluss::Error("Select an unlocked page first");
  page.validate_layout(columns, rows);
  if (columns == page.columns && rows == page.rows) return;
  // Every plot and card keeps its row and column when it still fits the new layout, its block of cells with it; a smaller layout then
  // only drops empty rows and columns. When one does not fit, or two would meet, all of them flow into the cells again, in order.
  if (page.columns && columns) {
    std::map<std::size_t, std::size_t> moved;   // old cell -> new cell
    std::set<std::size_t> used;
    bool fits = true;
    for (const auto& o : occupants_of(page)) {
      if (!o.cell) continue;
      const auto row = (o.cell - 1) / page.columns, column = (o.cell - 1) % page.columns;
      if (column + o.across > columns || row + o.down > rows) { fits = false; break; }
      for (std::size_t r = 0; r < o.down && fits; ++r)
        for (std::size_t c = 0; c < o.across && fits; ++c) fits = used.insert((row + r) * columns + column + c + 1).second;
      moved[o.cell] = row * columns + column + 1;
    }
    if (fits) {
      for (auto& v : page.visuals) if (const auto at = moved.find(v.cell); at != moved.end()) v.cell = at->second;
      for (auto& g : page.cards) if (g.parent.empty()) if (const auto at = moved.find(g.cell); at != moved.end()) g.cell = at->second;
      if (columns != page.columns) page.column_weights.clear();   // the sizes of a column or row that is gone have no place
      if (rows != page.rows) page.row_heights.clear();
      page.columns = columns;
      page.rows = rows;
      page.order_cells(0);
      return;
    }
  }
  page.columns = columns;
  page.rows = rows;
  page.column_weights.clear();   // the cells are new, so their sizes and blocks start again
  page.row_heights.clear();
  for (auto& v : page.visuals) v.merge_across = v.merge_down = 1;
  for (auto& g : page.cards) g.merge_across = g.merge_down = 1;
  // Each plot on its own, and each card, takes the next cell in the order they stand on the page; the plots of a card share its cell.
  std::size_t next = 0;
  std::set<std::string> placed;
  const auto place_card = [&](ReportPage::CardGrid& grid) {
    grid.cell = columns ? ++next : 0;
    placed.insert(grid.name);
    for (auto& v : page.visuals) if (page.top(v.card) == grid.name) v.cell = grid.cell;
  };
  const auto has_members = [&](const ReportPage::CardGrid& grid) {
    return std::any_of(page.visuals.begin(), page.visuals.end(), [&](const Visual& v) { return page.top(v.card) == grid.name; });
  };
  for (std::size_t i = 0; i <= page.visuals.size(); ++i) {
    for (auto& grid : page.cards) if (grid.parent.empty() && !has_members(grid) && grid.at == i) place_card(grid);
    if (i == page.visuals.size()) break;
    auto& v = page.visuals[i];
    if (v.card.empty()) v.cell = columns ? ++next : 0;
    else if (!placed.contains(page.top(v.card))) for (auto& grid : page.cards) if (grid.name == page.top(v.card)) place_card(grid);
  }
  page.settle_cards();
}

const Project::ReportPage::CardGrid* Project::ReportPage::card_grid(std::string_view name) const {
  const auto found = std::find_if(cards.begin(), cards.end(), [&](const CardGrid& grid) { return grid.name == name; });
  return found == cards.end() ? nullptr : &*found;
}

std::string Project::ReportPage::top(std::string_view card) const {
  std::string name(card);
  for (std::size_t hops = 0; hops <= EditorPolicy::max_card_depth; ++hops) {
    const auto* grid = card_grid(name);
    if (!grid || grid->parent.empty()) return name;
    name = grid->parent;
  }
  return name;
}

std::size_t Project::ReportPage::card_depth(std::string_view card) const {
  std::size_t depth = 1;
  std::string name(card);
  for (const auto* grid = card_grid(name); grid && !grid->parent.empty() && depth <= EditorPolicy::max_card_depth; grid = card_grid(name)) { ++depth; name = grid->parent; }
  return depth;
}

std::size_t Project::ReportPage::card_cell(std::string_view card) const {
  const auto* grid = card_grid(top(card));
  return grid ? grid->cell : 0;
}

bool Project::ReportPage::card_slot_free(const CardGrid& grid, std::size_t slot, const CardGrid* skip) const {
  if (!slot || slot > grid.columns * grid.rows) return false;
  for (const auto& other : cards) if (&other != skip && other.parent == grid.name && other.slot == slot) return false;
  for (const auto& v : visuals) {
    if (v.card != grid.name) continue;
    const auto row = (slot - 1) / grid.columns, column = (slot - 1) % grid.columns;
    const auto other_row = (v.slot - 1) / grid.columns, other_column = (v.slot - 1) % grid.columns;
    if (column >= other_column && column < other_column + v.across && row >= other_row && row < other_row + v.down) return false;
  }
  return true;
}

void Project::ReportPage::settle_cards() {
  // A card on the page sits where the plots of it and of the cards inside it begin; a card inside another sits where its own plots begin.
  for (auto& grid : cards) {
    if (!grid.parent.empty()) continue;
    const auto first = std::find_if(visuals.begin(), visuals.end(), [&](const Visual& v) { return !v.card.empty() && top(v.card) == grid.name; });
    if (first != visuals.end()) grid.at = static_cast<std::size_t>(first - visuals.begin());
    else if (columns) grid.at = static_cast<std::size_t>(std::count_if(visuals.begin(), visuals.end(), [&](const Visual& v) { return v.cell < grid.cell; }));
    else grid.at = std::min(grid.at, visuals.size());
  }
  for (std::size_t pass = 0; pass < EditorPolicy::max_card_depth; ++pass)
    for (auto& grid : cards) {
      if (grid.parent.empty()) continue;
      const auto first = std::find_if(visuals.begin(), visuals.end(), [&](const Visual& v) { return v.card == grid.name; });
      const auto* up = card_grid(grid.parent);
      if (first != visuals.end()) grid.at = static_cast<std::size_t>(first - visuals.begin());
      else grid.at = up ? up->at : 0;
      grid.cell = up ? up->cell : 0;
    }
}

// The plots of a card, and of the cards inside it, must follow each other, in the order of their cells; moving one away would split the card.
bool Project::ReportPage::cards_whole() const {
  const auto& plots = visuals;
  std::set<std::string> closed;
  for (std::size_t i = 0; i < plots.size(); ++i) {
    if (plots[i].card.empty()) continue;
    const auto owner = top(plots[i].card);
    if (closed.contains(owner)) return false;
    if (i + 1 == plots.size() || plots[i + 1].card.empty() || top(plots[i + 1].card) != owner) closed.insert(owner);
  }
  return true;
}

// The numbers of a list typed as "1, 2.5, 3": split at the commas, spaces round each dropped; anything else is refused.
static std::vector<double> size_list(const std::string& text, const char* what) {
  std::vector<double> sizes;
  for (std::size_t start = 0, at = 0; at != std::string::npos; start = at + 1) {
    at = text.find(',', start);
    auto part = text.substr(start, at == std::string::npos ? at : at - start);
    part.erase(0, part.find_first_not_of(' '));
    part.erase(part.find_last_not_of(' ') + 1);
    double size = 0.0;
    if (!parse_number(part, size) || !std::isfinite(size)) throw pluss::Error(std::string("Each ") + what + " must be a number");
    sizes.push_back(size);
  }
  return sizes;
}

void Project::card_command(std::string_view action, std::size_t index, std::string name, std::size_t columns, std::size_t rows, std::size_t cell, std::size_t visual, std::string heights) {
  auto& page = pages_.at(active_page_);
  if (index != active_page_ || page.locked) throw pluss::Error("Select an unlocked page first");
  const auto check_grid = [&] {
    if (!columns || !rows || columns > EditorPolicy::max_card_cells / rows) throw pluss::Error("A card holds at most " + std::to_string(EditorPolicy::max_card_cells) + " cells");
  };
  const auto grid = std::find_if(page.cards.begin(), page.cards.end(), [&](const auto& g) { return g.name == name; });
  const auto container_shape = [&](const std::string& direction, std::size_t items) {   // the cells of a container: its items in a line
    if (direction != "horizontal" && direction != "vertical") throw pluss::Error("A container is horizontal or vertical");
    if (!items || items > EditorPolicy::max_card_cells) throw pluss::Error("A container holds at most " + std::to_string(EditorPolicy::max_card_cells) + " items");
    return direction == "horizontal" ? std::pair<std::size_t, std::size_t>{items, 1} : std::pair<std::size_t, std::size_t>{1, items};
  };
  if (action == "addContainer") {
    // A container on the page, in a cell or a merged block of the layout; `name` is its direction and `columns` the number of items.
    const auto [across, down] = container_shape(name, columns);
    std::size_t number = 1;
    while (page.card_grid("Container " + std::to_string(number))) ++number;
    page.cards.push_back({"Container " + std::to_string(number), across, down, page.visuals.size(), page.free_cell(cell)});
    page.cards.back().direction = name;
    page.settle_cards();
    return;
  }
  if (action == "addCard") {
    check_grid();
    std::size_t number = 1;
    const auto taken = [&](const std::string& candidate) {
      return std::any_of(page.cards.begin(), page.cards.end(), [&](const auto& g) { return g.name == candidate; });
    };
    while (taken("Card " + std::to_string(number))) ++number;
    const auto where = page.free_cell(cell);   // zero on a flowing page
    page.cards.push_back({"Card " + std::to_string(number), columns, rows, page.visuals.size(), where});
    page.settle_cards();
    return;
  }
  // The sizes of the tracks of any grid, the page's or a card's, follow one rule and are set in one place: one number for each track,
  // kept as given, so they read back unchanged; empty makes the tracks equal. A track must be above zero, except a row of the page,
  // where zero lets the row fit its content.
  if (action == "weightColumns" || action == "heightRows" || action == "heightCard" || action == "weightCard") {
    const bool columns_axis = action == "weightColumns" || action == "weightCard", on_card = action == "heightCard" || action == "weightCard";
    if (on_card ? grid == page.cards.end() : !page.columns)
      throw pluss::Error(on_card ? "Unknown card" : "Sizes of cells need a layout of rows and columns");
    std::string& stored = on_card ? (columns_axis ? grid->weights : grid->heights) : (columns_axis ? page.column_weights : page.row_heights);
    const std::size_t count = on_card ? (columns_axis ? grid->columns : grid->rows) : (columns_axis ? page.columns : page.rows);
    const bool zero_fits = !on_card && !columns_axis;
    if (!heights.empty()) {
      const auto sizes = size_list(heights, "size");
      if (sizes.size() != count)
        throw pluss::Error("Give " + std::to_string(count) + " sizes, one for each " + (columns_axis ? "column" : "row") + (on_card ? " of the card" : " of the layout"));
      for (const double size : sizes)
        if (zero_fits ? size < 0.0 : size <= 0.0) throw pluss::Error(zero_fits ? "Each height must be a number, zero or more" : "Each size must be a number above zero");
    }
    stored = heights;
    return;
  }
  if (grid == page.cards.end()) throw pluss::Error("Unknown card");
  if (action == "resizeCard") {
    check_grid();
    for (const auto& v : page.visuals) {
      if (v.card != name) continue;
      const auto row = (v.slot - 1) / grid->columns, column = (v.slot - 1) % grid->columns;
      if (row + v.down > rows || column + v.across > columns) throw pluss::Error("A plot sits in cells the smaller card would not have");
    }
    for (const auto& inner : page.cards) {
      if (inner.parent != name) continue;
      if ((inner.slot - 1) / grid->columns >= rows || (inner.slot - 1) % grid->columns >= columns) throw pluss::Error("A card sits in cells the smaller card would not have");
    }
    for (auto& v : page.visuals)
      if (v.card == name) v.slot = (v.slot - 1) / grid->columns * columns + (v.slot - 1) % grid->columns + 1;
    for (auto& inner : page.cards)
      if (inner.parent == name) inner.slot = (inner.slot - 1) / grid->columns * columns + (inner.slot - 1) % grid->columns + 1;
    if (grid->rows != rows) grid->heights.clear();   // the rows are new: they start equal
    if (grid->columns != columns) grid->weights.clear();   // so are the columns
    grid->columns = columns;
    grid->rows = rows;
    return;
  }
  if (action == "spaceCard") {
    // The padding of the card and the gap between its cells, in rem, kept as given.
    if (!heights.empty()) {
      const auto sizes = size_list(heights, "space");
      if (sizes.size() != 2) throw pluss::Error("Give the padding and the gap, as two numbers separated by a comma");
      for (const double size : sizes) if (size < 0.0 || size > EditorPolicy::max_card_space) throw pluss::Error("Each space must be a number from zero to " + std::to_string(static_cast<int>(EditorPolicy::max_card_space)));
    }
    grid->space = heights;
    return;
  }
  if (action == "mergeCard") {
    // `columns` and `rows` are how many cells of the page's layout the card covers.
    page.check_merge(grid->cell, columns, rows, &*grid);
    grid->merge_across = columns;
    grid->merge_down = rows;
    return;
  }
  if (action == "placeCard") {
    if (!page.columns) throw pluss::Error("Cards move on a layout of rows and columns; on a flowing page, move the plots");
    if (!cell || cell > page.columns * page.rows) throw pluss::Error("Invalid cell");
    page.swap_cells(grid->cell, cell);
    page.order_cells(cell);
    return;
  }
  if (action == "takePlot") {
    // A plot that stands on its own joins the card, in the free cell `cell` of the card's grid; the page cell it held is free again.
    if (visual >= page.visuals.size()) throw pluss::Error("Unknown plot");
    if (!page.visuals[visual].card.empty()) throw pluss::Error("The plot is already in a card");
    Visual probe = page.visuals[visual];
    probe.slot = cell;
    probe.across = probe.down = 1;
    if (!page.card_has_room(*grid, probe)) throw pluss::Error("Choose a free cell of the card");
    auto next = page;
    auto plot = next.visuals[visual];
    next.visuals.erase(next.visuals.begin() + static_cast<std::ptrdiff_t>(visual));
    plot.card = name;
    plot.slot = cell;
    plot.across = plot.down = 1;
    const auto root = next.top(name);
    const auto* base = next.card_grid(root);
    plot.cell = base->cell;
    auto place = std::find_if(next.visuals.rbegin(), next.visuals.rend(), [&](const Visual& v) { return !v.card.empty() && next.top(v.card) == root; });
    const auto at = place == next.visuals.rend() ? std::min(base->at > visual ? base->at - 1 : base->at, next.visuals.size())
                                                 : static_cast<std::size_t>(next.visuals.rend() - place);
    next.visuals.insert(next.visuals.begin() + static_cast<std::ptrdiff_t>(at), std::move(plot));
    next.selected = at;
    next.settle_cards();
    if (!next.cards_whole()) throw pluss::Error("A plot in a card must stay with its card");
    page = std::move(next);
    return;
  }
  if (action == "nestCard") {
    // A new card, or with `heights` set to a direction a new container, in a free cell of this container. Only a container holds other items.
    if (grid->direction.empty()) throw pluss::Error("A card holds plots; put a card or a container inside a container");
    const bool inner_container = !heights.empty();
    if (inner_container) std::tie(columns, rows) = container_shape(heights, columns);
    else check_grid();
    if (page.card_depth(name) >= EditorPolicy::max_card_depth) throw pluss::Error("Containers nest at most " + std::to_string(EditorPolicy::max_card_depth) + " deep");
    if (!page.card_slot_free(*grid, cell)) throw pluss::Error("Choose a free item of the container");
    std::size_t number = 1;
    const std::string prefix = inner_container ? "Container " : "Card ";
    while (page.card_grid(prefix + std::to_string(number))) ++number;
    ReportPage::CardGrid inner{prefix + std::to_string(number), columns, rows, grid->at, grid->cell};
    inner.direction = inner_container ? heights : std::string{};
    inner.parent = name;
    inner.slot = cell;
    page.cards.push_back(std::move(inner));
    page.settle_cards();
    return;
  }
  if (action == "removeCard") {
    // The plots of the card stand on their own again: the first in the card's cell, the others in free cells of the layout.
    auto next = page;
    const auto at = std::find_if(next.cards.begin(), next.cards.end(), [&](const auto& g) { return g.name == name; });
    if (std::any_of(next.cards.begin(), next.cards.end(), [&](const auto& g) { return g.parent == name; })) throw pluss::Error("Remove the cards inside " + name + " first");
    if (!at->parent.empty()) {   // a card inside another: its plots have no cell of the page to return to, so it must be empty
      if (std::any_of(next.visuals.begin(), next.visuals.end(), [&](const Visual& v) { return v.card == name; })) throw pluss::Error("Move or remove the plots of " + name + " first");
      next.cards.erase(at);
      next.settle_cards();
      page = std::move(next);
      return;
    }
    const auto freed = at->cell;
    next.cards.erase(at);
    bool first = true;
    for (auto& v : next.visuals) if (v.card == name) { v.card.clear(); v.slot = 0; v.across = v.down = 1; if (next.columns) v.cell = first ? freed : 0; first = false; }
    if (next.columns) {
      for (auto& v : next.visuals) if (!v.cell) v.cell = next.free_cell(0);
      next.order_cells(freed);
    }
    next.settle_cards();
    page = std::move(next);
    return;
  }
  throw pluss::Error("Unknown card command");
}

const Project::ReportPage::Panel* Project::ReportPage::panel_named(std::string_view name) const {
  const auto at = std::find_if(panels.begin(), panels.end(), [&](const Panel& p) { return p.name == name; });
  return at == panels.end() ? nullptr : &*at;
}
std::vector<canvas::Rect> Project::ReportPage::panel_boxes() const {
  std::vector<canvas::Rect> boxes;
  for (const auto& p : panels) boxes.push_back(p.box);
  return boxes;
}
std::vector<std::size_t> Project::ReportPage::cards_of(std::string_view panel) const {
  std::vector<std::size_t> found;
  for (std::size_t i = 0; i < visuals.size(); ++i) if (visuals[i].panel == panel) found.push_back(i);
  return found;
}
std::vector<canvas::Rect> Project::ReportPage::card_boxes(const std::vector<std::size_t>& cards) const {
  std::vector<canvas::Rect> boxes;
  for (const auto i : cards) boxes.push_back(visuals[i].box);
  return boxes;
}
std::optional<canvas::Rect> Project::ReportPage::room_in(std::string_view panel) const {
  // The first free box of a standard size, trying places from the top left in steps; a smaller box when the standard one does not fit.
  const auto others = card_boxes(cards_of(panel));
  const canvas::Rect bounds{0, 0, canvas::whole, canvas::whole};
  for (long size = EditorPolicy::canvas_card_size; size >= EditorPolicy::canvas_least; size /= 2)
    for (long y = 0; y + size <= canvas::whole; y += EditorPolicy::canvas_step)
      for (long x = 0; x + size <= canvas::whole; x += EditorPolicy::canvas_step)
        if (canvas::fits(others, {x, y, size, size}, bounds)) return canvas::Rect{x, y, size, size};
  return std::nullopt;
}

void Project::canvas_command(std::string_view action, std::size_t index, std::string name, long x, long y, long w, long h, std::string extra, std::size_t visual) {
  auto& page = pages_.at(active_page_);
  if (index != active_page_ || page.locked) throw pluss::Error("Select an unlocked page first");
  if (!page.canvas) throw pluss::Error("This page is not a canvas page");
  const canvas::Rect canvas_box{0, 0, canvas::whole, canvas::whole};
  const auto edge_of = [&]() {
    if (extra == "left") return canvas::Edge::Left;
    if (extra == "right") return canvas::Edge::Right;
    if (extra == "top") return canvas::Edge::Top;
    if (extra == "bottom") return canvas::Edge::Bottom;
    throw pluss::Error("An edge is left, right, top or bottom");
  };
  const auto position = [&](std::string_view panel_name) {
    const auto at = std::find_if(page.panels.begin(), page.panels.end(), [&](const auto& p) { return p.name == panel_name; });
    if (at == page.panels.end()) throw pluss::Error("Unknown section");
    return static_cast<std::size_t>(at - page.panels.begin());
  };
  if (action == "addPanel") {
    if (page.panels.size() >= EditorPolicy::max_canvas_panels) throw pluss::Error("Section limit reached");
    const auto landed = canvas::drop(page.panel_boxes(), canvas_box, x, y, w ? w : EditorPolicy::canvas_panel_size, h ? h : EditorPolicy::canvas_panel_size);
    if (!landed) throw pluss::Error("There is no room there: make space by resizing the sections first");
    std::size_t number = 1;
    while (page.panel_named("Section " + std::to_string(number))) ++number;
    page.panels.push_back({"Section " + std::to_string(number), *landed});
    return;
  }
  if (action == "movePanel") {
    const auto at = position(name);
    const auto& box = page.panels[at].box;
    const auto landed = canvas::drop(page.panel_boxes(), canvas_box, x, y, box.w, box.h, at);
    if (!landed) throw pluss::Error("There is no room there: make space by resizing the sections first");
    page.panels[at].box = *landed;
    return;
  }
  if (action == "dragEdge") {
    const auto at = position(name);
    auto next = page.panel_boxes();
    if (extra == "corner") {   // the bottom right corner moves the right edge and the bottom edge together
      next = canvas::drag_edge(next, at, canvas::Edge::Right, x, canvas_box);
      next = canvas::drag_edge(next, at, canvas::Edge::Bottom, y, canvas_box);
    } else next = canvas::drag_edge(next, at, edge_of(), extra == "left" || extra == "right" ? x : y, canvas_box);
    for (std::size_t i = 0; i < next.size(); ++i) page.panels[i].box = next[i];
    return;
  }
  if (action == "evenPanel") {
    // Every card of the section takes an equal share of it; a later drag overrides it.
    const auto at = position(name);
    const auto cards = page.cards_of(name);
    // `w` and `h` are the section as drawn, in pixels; without them its box on the stage gives the shape.
    const auto& box = page.panels[at].box;
    const auto cells = canvas::equal(cards.size(), w > 0 && h > 0 ? static_cast<double>(w) / static_cast<double>(h) : static_cast<double>(box.w) / static_cast<double>(std::max(1L, box.h)));
    for (std::size_t i = 0; i < cards.size(); ++i) page.visuals[cards[i]].box = cells[i];
    return;
  }
  if (action == "renameSection") {
    // A section's name is its own to choose: the cards that sit in it follow it, and no two sections on a page share one.
    const auto at = position(name);
    const std::string given(extra);
    const auto first = given.find_first_not_of(' '), last = given.find_last_not_of(' ');
    if (first == std::string::npos) throw pluss::Error("A section needs a name");
    const auto trimmed = given.substr(first, last - first + 1);
    if (trimmed.size() > EditorPolicy::max_name_length) throw pluss::Error("A section name is at most " + std::to_string(EditorPolicy::max_name_length) + " characters");
    if (trimmed == name) return;
    if (page.panel_named(trimmed)) throw pluss::Error("Another section is already named " + trimmed);
    for (auto& visual : page.visuals) if (visual.panel == name) visual.panel = trimmed;
    page.panels[at].name = trimmed;
    return;
  }
  if (action == "styleSection") {
    const auto json = JsonReader(extra).parse();
    if (!json) throw pluss::Error("Invalid style");
    page.panels[position(name)].style = style::validate(*json);
    return;
  }
  if (action == "removePanel") {
    const auto at = position(name);
    if (!page.cards_of(name).empty()) throw pluss::Error("Move or remove the cards of " + name + " first");
    page.panels.erase(page.panels.begin() + static_cast<std::ptrdiff_t>(at));
    return;
  }
  if (action == "putCard" || action == "dragCardEdge") {
    if (visual >= page.visuals.size()) throw pluss::Error("Unknown plot");
    auto& card = page.visuals[visual];
    if (action == "putCard") {
      position(name);
      auto cards = page.cards_of(name);
      const auto self = std::find(cards.begin(), cards.end(), visual);
      std::optional<std::size_t> skip;
      if (self != cards.end()) skip = static_cast<std::size_t>(self - cards.begin());
      const auto landed = canvas::drop(page.card_boxes(cards), canvas_box, x, y, w ? w : (card.panel == name ? card.box.w : EditorPolicy::canvas_card_size),
                                       h ? h : (card.panel == name ? card.box.h : EditorPolicy::canvas_card_size), skip);
      if (!landed) throw pluss::Error("There is no room there in " + name);
      card.panel = name;
      card.box = *landed;
      return;
    }
    if (card.panel.empty()) throw pluss::Error("The plot is not in a section");
    auto cards = page.cards_of(card.panel);
    const auto self = static_cast<std::size_t>(std::find(cards.begin(), cards.end(), visual) - cards.begin());
    auto next = page.card_boxes(cards);
    if (extra == "corner") {
      next = canvas::drag_edge(next, self, canvas::Edge::Right, x, canvas_box);
      next = canvas::drag_edge(next, self, canvas::Edge::Bottom, y, canvas_box);
    } else next = canvas::drag_edge(next, self, edge_of(), extra == "left" || extra == "right" ? x : y, canvas_box);
    for (std::size_t i = 0; i < cards.size(); ++i) page.visuals[cards[i]].box = next[i];
    return;
  }
  if (action.find("Pocket") != std::string_view::npos || action == "styleCard") {
    if (visual >= page.visuals.size()) throw pluss::Error("Unknown plot");
    auto& card = page.visuals[visual];
    if (card.panel.empty()) throw pluss::Error("The plot is not in a section");
    auto& layout = card.pockets;
    if (action == "styleCard") {
      const auto json = JsonReader(extra).parse();
      if (!json) throw pluss::Error("Invalid style");
      card.style = style::validate(*json);
    } else if (action == "addPocket") (void)pocket::add(layout, "text", extra);
    else if (action == "removePocket") pocket::remove(layout, name);
    else if (action == "placePocket") pocket::place(layout, name, x, y);
    else if (action == "dragPocketEdge") pocket::drag(layout, name, edge_of(), extra == "left" || extra == "right" ? x : y);
    else if (action == "evenPocket") pocket::even(layout, w > 0 && h > 0 ? static_cast<double>(w) / static_cast<double>(h) : static_cast<double>(card.box.w) / static_cast<double>(std::max(1L, card.box.h)));
    else if (action == "textPocket") {
      layout.index_of(name);
      if (name == pocket::main_id) throw pluss::Error("The main pocket holds the card's content");
      for (auto& item : layout.items) if (item.id == name) item.text = extra;
    } else if (action == "stylePocket") {
      const auto json = JsonReader(extra).parse();
      if (!json) throw pluss::Error("Invalid style");
      layout.style_of(name) = style::validate(*json);
    } else throw pluss::Error("Unknown canvas command");
    return;
  }
  throw pluss::Error("Unknown canvas command");
}

std::string Project::canvas_preview(std::size_t index, std::string name, long x, long y, long w, long h, std::string_view panel, std::size_t visual) const {
  const auto& page = pages_.at(active_page_);
  if (index != active_page_ || !page.canvas) return "null";
  const canvas::Rect canvas_box{0, 0, canvas::whole, canvas::whole};
  std::optional<canvas::Rect> landed;
  if (panel.empty()) {   // a section: the one named, or a new one when no name is given
    const auto at = std::find_if(page.panels.begin(), page.panels.end(), [&](const auto& p) { return p.name == name; });
    const auto boxes = page.panel_boxes();
    if (at == page.panels.end()) landed = canvas::drop(boxes, canvas_box, x, y, w ? w : EditorPolicy::canvas_panel_size, h ? h : EditorPolicy::canvas_panel_size);
    else landed = canvas::drop(boxes, canvas_box, x, y, at->box.w, at->box.h, static_cast<std::size_t>(at - page.panels.begin()));
  } else {   // a card in a section
    if (!page.panel_named(panel)) return "null";
    auto cards = page.cards_of(panel);
    const auto self = std::find(cards.begin(), cards.end(), visual);
    std::optional<std::size_t> skip;
    if (self != cards.end()) skip = static_cast<std::size_t>(self - cards.begin());
    const bool same = visual < page.visuals.size() && page.visuals[visual].panel == panel;
    landed = canvas::drop(page.card_boxes(cards), canvas_box, x, y, w ? w : (same ? page.visuals[visual].box.w : EditorPolicy::canvas_card_size),
                          h ? h : (same ? page.visuals[visual].box.h : EditorPolicy::canvas_card_size), skip);
  }
  if (!landed) return "null";
  return "{\"x\":" + std::to_string(landed->x) + ",\"y\":" + std::to_string(landed->y) + ",\"w\":" + std::to_string(landed->w) + ",\"h\":" + std::to_string(landed->h) + "}";
}

void Project::visual_command(std::string_view action, std::size_t index, std::size_t visual,
                             std::size_t to, std::size_t width, std::size_t height) {
  auto& page = pages_.at(active_page_);
  auto& items = page.visuals;
  if (index != active_page_ || visual >= items.size()) throw pluss::Error("Unknown plot");
  if (action == "selectVisual") { page.selected = visual; return; }
  page.pick.reset();   // the other commands move or remove plots, so the picked plot may no longer be the same one
  page.drill.reset();
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (action == "copyLayout") {
    // The layout of a number card (its lines, text boxes and trend box) is copied to every other number card on the page; each keeps its own value, name and comparison.
    const auto& source = items[visual];
    if (source.plot != "kpi") throw pluss::Error("Select a number card first");
    static const char* const layout[] = {"kpiAlign", "kpiNameSize", "kpiParts", "kpiTexts", "kpiTrendBox"};
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (i == visual || items[i].plot != "kpi") continue;
      for (const char* key : layout) {
        if (const auto found = source.settings.find(key); found != source.settings.end()) items[i].settings[key] = found->second;
        else items[i].settings.erase(key);
      }
    }
    return;
  }
  if (action == "spanVisual") {
    auto& plot = items[visual];
    const auto* grid = page.card_grid(plot.card);
    if (!grid) {   // a plot on its own covers cells of the page's layout
      page.check_merge(plot.cell, width, height, &plot);
      plot.merge_across = width;
      plot.merge_down = height;
      page.selected = visual;
      return;
    }
    Visual probe = plot;
    probe.across = width;
    probe.down = height;
    if (!page.card_has_room(*grid, probe, &plot)) throw pluss::Error("The plot would reach outside the card or cover another plot");
    plot.across = width;
    plot.down = height;
    page.selected = visual;
  } else if (action == "placeVisual") {
    if (!to || to > page.columns * page.rows) throw pluss::Error("Invalid cell");
    if (!items[visual].card.empty()) throw pluss::Error("A plot in a card stays in its card; move the card instead");
    page.swap_cells(items[visual].cell, to);
    page.order_cells(to);
  } else if (action == "moveVisual") {
    if (page.columns) throw pluss::Error("Move to a cell instead");
    if (to >= items.size()) throw pluss::Error("Unknown destination");
    const auto before = items;
    if (visual < to) std::rotate(items.begin()+visual, items.begin()+visual+1, items.begin()+to+1);
    if (visual > to) std::rotate(items.begin()+to, items.begin()+visual, items.begin()+visual+1);
    if (!page.cards_whole()) {
      items = before;
      throw pluss::Error("A plot in a card stays in its card; move it to another cell of the card instead");
    }
    page.settle_cards();
    page.selected = to;
  } else if (action == "resizeVisual") {
    if (page.columns) throw pluss::Error("Use flexible layout to resize plots");
    items[visual].resize(width, height);
    page.selected = visual;
  } else if (action == "removeVisual") {
    items.erase(items.begin()+visual);
    for (auto& grid : page.cards) if (grid.at > visual) --grid.at;
    page.settle_cards();
    if (page.selected > visual || (page.selected && page.selected == items.size())) --page.selected;
    if (items.empty()) { page.table.clear(); page.filter.reset(); page.slicers.clear(); }
  } else throw pluss::Error("Unknown plot command");
}

// The period a slicer on the period column makes current: the end of a range, or the greatest of a list. An open end, or no
// value, leaves the latest period in the rows current.
static std::string current_period(std::string_view chosen) {
  std::string best;
  bool numeric = true;
  std::size_t start = 0;
  while (start <= chosen.size()) {
    const auto stop = chosen.find(EditorPolicy::list_separator, start);
    auto part = chosen.substr(start, stop == std::string_view::npos ? std::string_view::npos : stop - start);
    if (const auto cut = part.rfind(EditorPolicy::range_separator); cut != std::string_view::npos) part = part.substr(cut + 1);
    if (part.empty()) return {};
    const std::string text(part);
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    numeric = numeric && end && *end == '\0';
    const bool greater = best.empty() || (numeric ? value > std::strtod(best.c_str(), nullptr) : text > best);
    if (greater) best = text;
    if (stop == std::string_view::npos) break;
    start = stop + 1;
  }
  return best;
}

// Choices for each slicer: distinct text values, or the numeric bounds. A column with more values than a list can
// show is refused, so a slicer never silently drops choices.
// Shortest text that reads back as the same number.
std::string number_text(double value) {
  std::array<char, 32> buffer;
  const auto end = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value).ptr;
  return {buffer.data(), end};
}

static std::string slicer_options_json(const pluss::table::DataFrame& frame, const std::vector<ProjectStep>& slicers) {
  std::string json = "{";
  for (const auto& slicer : slicers) {
    if (json.size() > 1) json += ',';
    const auto column = slicer.relation == "range" ? operations::as_numbers(frame.features(slicer.feature))
                      : slicer.relation == "text_in" ? operations::as_text(frame.features(slicer.feature)) : frame.features(slicer.feature);
    json += json_string(slicer.feature) + ":";
    if (slicer.relation == "range") {
      json += "{\"min\":" + json_string(number_text(column.min().to_dbl())) + ",\"max\":" + json_string(number_text(column.max().to_dbl())) + "}";
      continue;
    }
    if (slicer.relation == "date_range") {   // the first and last day, as calendar dates
      const auto day = [](const auto& value) { return value.to_str().substr(0, EditorPolicy::calendar_date_chars); };
      json += "{\"min\":" + json_string(day(column.min())) + ",\"max\":" + json_string(day(column.max())) + "}";
      continue;
    }
    const auto values = column.distinct();
    if (values.size() > EditorPolicy::max_slicer_options)
      throw pluss::Error(slicer.feature + " has too many distinct values for a list slicer");
    json += "{\"values\":[";
    bool first = true;
    for (const std::string_view value : values.as_note().vector()) {
      if (!first) json += ',';
      first = false;
      json += json_string(value);
    }
    json += "]}";
  }
  return json + "}";
}

std::string Project::Visual::fields_json() const {
  return "\"group\":" + json_string(group) + ",\"measure\":" + json_string(measure) +
         (z.empty() ? "" : ",\"z\":" + json_string(z)) +
         (panel.empty() ? std::string() : ",\"panel\":" + json_string(panel) + ",\"bx\":" + json_string(std::to_string(box.x)) + ",\"by\":" + json_string(std::to_string(box.y)) +
                                          ",\"bw\":" + json_string(std::to_string(box.w)) + ",\"bh\":" + json_string(std::to_string(box.h)) + pockets_json(style, pockets)) +
         (merge_across > 1 || merge_down > 1 ? ",\"mergeAcross\":" + json_string(std::to_string(merge_across)) + ",\"mergeDown\":" + json_string(std::to_string(merge_down)) : std::string()) +
         (tooltip.empty() ? std::string() : ",\"tooltip\":" + json_string(tooltip)) +
         (card.empty() ? std::string() : ",\"card\":" + json_string(card) + ",\"slot\":" + json_string(std::to_string(slot)) +
                                   (across > 1 || down > 1 ? ",\"across\":" + json_string(std::to_string(across)) + ",\"down\":" + json_string(std::to_string(down)) : std::string())) +
         (bind.empty() ? std::string() : ",\"bind\":" + pluss::bi::detail::json_object({bind.begin(), bind.end()})) +
         (levels.empty() ? std::string() : ",\"levels\":" + [&] {
            std::string list = "[";
            for (const auto& level : levels) list += (list.size() > 1 ? "," : "") + json_string(level);
            return list + "]"; }()) +
         ",\"colour\":" + json_string(colour) + ",\"plot\":" + json_string(plot) +
         ",\"cell\":" + json_string(std::to_string(cell)) +
         ",\"width\":" + json_string(std::to_string(width)) + ",\"height\":" + json_string(std::to_string(height)) +
         ",\"settings\":" + pluss::bi::detail::json_object({settings.begin(), settings.end()});
}

std::string Project::page_spec_json(const ReportPage& page, bool project_selected, bool with_selection) const {
  std::string json;
  json += "{\"name\":" + json_string(page.name) + ",\"table\":" + json_string(page.table) +
          ",\"columns\":" + json_string(std::to_string(page.columns)) +
          ",\"rows\":" + json_string(std::to_string(page.rows)) +
          (page.column_weights.empty() ? std::string() : ",\"weightColumns\":" + json_string(page.column_weights)) +
          (page.row_heights.empty() ? std::string() : ",\"rowHeights\":" + json_string(page.row_heights)) + ",\"cards\":[" + [&] {
            std::string list;
            for (const auto& grid : page.cards)
              list += (list.empty() ? "" : ",") + std::string("{\"name\":") + json_string(grid.name) + ",\"columns\":" + json_string(std::to_string(grid.columns)) +
                      ",\"rows\":" + json_string(std::to_string(grid.rows)) + ",\"at\":" + json_string(std::to_string(grid.at)) +
                      ",\"cell\":" + json_string(std::to_string(grid.cell)) + ",\"heights\":" + json_string(grid.heights) + ",\"weights\":" + json_string(grid.weights) + ",\"space\":" + json_string(grid.space) + (grid.parent.empty() ? std::string() : ",\"parent\":" + json_string(grid.parent) + ",\"slot\":" + json_string(std::to_string(grid.slot))) +
                      (grid.direction.empty() ? std::string() : ",\"direction\":" + json_string(grid.direction)) +
                      ",\"mergeAcross\":" + json_string(std::to_string(grid.merge_across)) + ",\"mergeDown\":" + json_string(std::to_string(grid.merge_down)) + "}";
            return list; }() + "]" +
          (page.canvas ? ",\"canvas\":\"true\",\"stageAspect\":" + std::to_string(canvas_ratio()) + ",\"panels\":[" + [&] {
            std::string list;
            for (const auto& p : page.panels)
              list += (list.empty() ? "" : ",") + std::string("{\"name\":") + json_string(p.name) + ",\"x\":" + json_string(std::to_string(p.box.x)) + ",\"y\":" + json_string(std::to_string(p.box.y)) +
                      ",\"w\":" + json_string(std::to_string(p.box.w)) + ",\"h\":" + json_string(std::to_string(p.box.h)) + ",\"style\":" + settings_json(p.style) + "}";
            return list; }() + "]" : std::string()) +
          (with_selection ? ",\"selected\":" + json_string(std::to_string(page.selected)) : std::string()) + ",\"visuals\":[";
  for (const auto& visual : page.visuals) {
    if (json.back() != '[') json += ',';
    json += "{" + visual.fields_json();
    // What the visual shows and wears: its own settings over the page's and the project's, as the engine resolved them.
    if (project_selected) {
      const auto resolved = plot_settings(page, visual, false);
      json += ",\"effective\":" + pluss::bi::detail::json_object({resolved.begin(), resolved.end()});
    }
    json += "}";
  }
  json += ']';
  // Keep the original report API's selected-chart fields out of persisted manifests.
  if (project_selected && with_selection) json += "," + (page.visuals.empty() ? Visual{} : page.visuals.at(page.selected)).fields_json();
  json +=
          ",\"filter\":" + (page.filter ? step_json(*page.filter) : "null") +
          ",\"slicers\":" + steps_json(page.slicers) +
          ",\"defaults\":" + pluss::bi::detail::json_object({page.defaults.begin(), page.defaults.end()}) +
          ",\"bookmarks\":" + [&] {
            std::string list = "[";
            for (const auto& mark : page.bookmarks) {
              list += (list.size() > 1 ? "," : "") + std::string("{\"name\":") + json_string(mark.name) +
                      ",\"filter\":" + (mark.filter ? step_json(*mark.filter) : "null") + ",\"slicers\":" + steps_json(mark.slicers) +
                      ",\"pick\":" + (mark.pick ? "{\"visual\":" + json_string(std::to_string(mark.pick->visual)) + ",\"feature\":" + json_string(mark.pick->feature) + ",\"values\":" + string_list_json(mark.pick->values) + "}" : "null") +
                      ",\"drill\":" + (mark.drill ? "{\"visual\":" + json_string(std::to_string(mark.drill->visual)) + ",\"path\":" + string_list_json(mark.drill->path) + "}" : "null") + "}";
            }
            return list + "]"; }() +
          ",\"heading\":" + json_string(page.heading) +
          ",\"links\":" + [&] {
            std::string list = "[";
            for (const auto& link : page.links)
              list += (list.size() > 1 ? "," : "") + std::string("{\"label\":") + json_string(link.label) + ",\"target\":" + json_string(link.target) + ",\"carry\":" + json_string(link.carry) + ",\"icon\":" + json_string(link.icon) + "}";
            return list + "]"; }() +
          ",\"tabColour\":" + json_string(page.tab_colour) +
          ",\"hidden\":" + (page.hidden ? "true" : "false") +
          ",\"locked\":" + (page.locked ? "true" : "false") + "}";
  return json;
}

std::string Project::pages_json(bool project_selected, bool active_only) const {
  std::string json = "{\"active\":" + json_string(std::to_string(active_page_)) + ",\"pages\":[";
  for (std::size_t at = 0; at < pages_.size(); ++at) {
    const auto& page = pages_[at];
    if (json.back() != '[') json += ',';
    if (active_only && at != active_page_)
      json += "{\"name\":" + json_string(page.name) + ",\"table\":" + json_string(page.table) + ",\"tabColour\":" + json_string(page.tab_colour) +
              ",\"hidden\":" + (page.hidden ? "true" : "false") + ",\"locked\":" + (page.locked ? "true" : "false") + ",\"visuals\":[],\"slicers\":[],\"links\":[],\"bookmarks\":[],\"settings\":{},\"stub\":true}";
    else json += page_spec_json(page, project_selected, true);
  }
  std::string specs;
  for (const auto& [name, spec] : parameter_specs_) {
    std::string options;
    for (const auto& option : spec.options) options += (options.empty() ? "" : ",") + json_string(option);
    specs += (specs.empty() ? "" : ",") + json_string(name) + ":{\"kind\":" + json_string(spec.kind) + ",\"options\":[" + options + "],\"low\":" + json_string(std::to_string(spec.low)) +
             ",\"high\":" + json_string(std::to_string(spec.high)) + ",\"step\":" + json_string(std::to_string(spec.step)) + "}";
  }
  return json + "],\"parameters\":" + pluss::bi::detail::json_object({parameters_.begin(), parameters_.end()}) + ",\"parameterSpecs\":{" + specs + "}," + report_settings_json() + "}";
}

// A fixed sample table drawn through the same renderer as a real visual, so a thumbnail is what the kind looks like.
// Values follow formulas of the row number: a smooth curve plus a step per category, and a second wave for depth.
std::string Project::plot_previews_json() {
  static const std::string cached = [] {
    constexpr std::size_t rows = 36, categories = 4, depths = 3;
    constexpr double wave = 0.5, wave_depth = 0.3, level = 10.0, swing = 6.0, step = 3.0, slope = 0.6;
    static const std::array<const char*, categories> category_names{"A", "B", "C", "D"};
    static const std::array<const char*, depths> depth_names{"P", "Q", "R"};
    std::vector<std::string> category, depth;
    std::vector<double> x, y, z;
    for (std::size_t i = 0; i < rows; ++i) {
      category.emplace_back(category_names[i % categories]);
      depth.emplace_back(depth_names[(i / categories) % depths]);
      x.push_back(static_cast<double>(i));
      y.push_back(level + slope * static_cast<double>(i) + swing * std::sin(wave * static_cast<double>(i)) + step * static_cast<double>(i % categories));
      z.push_back(level + swing * std::cos(wave_depth * static_cast<double>(i)));
    }
    const operations::Frame sample(std::vector<std::pair<std::string, pluss::table::Shelf>>{
        {"Category", pluss::table::Shelf(pluss::make_note(category))}, {"Depth", pluss::table::Shelf(pluss::make_note(depth))},
        {"X", pluss::table::Shelf(pluss::make_series(x))}, {"Y", pluss::table::Shelf(pluss::make_series(y))},
        {"Z", pluss::table::Shelf(pluss::make_series(z))}});
    // A thumbnail is small, so marks and lines are drawn at the largest size the style allows.
    const auto largest = std::to_string(charts::max_scale);
    const charts::Settings plain{{"showTitle", "false"}, {"markerSize", largest}, {"lineWidth", largest}};
    const FormatOf format_of = [](const std::string&) { return NumberFormat{}; };
    std::string out = "{\"previews\":{";
    for (const auto& kind : plot_kinds) {
      if (kind.family.animated || kind.family.data) continue;   // drawn by the browser, not as one picture
      const bool spatial = kind.capabilities.dimensions == charts::Dimensions::Spatial;
      const std::string group = kind.family.numeric_x ? "X" : "Category";
      const std::string depth = kind.is_grid() || (!kind.family.depth_label.empty() && !kind.family.depth_numeric) ? "Depth" : spatial ? "Z" : "";
      try {
        const auto drawn = JsonReader(report_summary(sample, group, "Y", depth, NumberFormat{}, EditorPolicy::default_plot_colour, kind, plain, format_of, nullptr, nullptr)).parse();
        if (!drawn || !drawn->get("svg")) continue;
        if (out.back() != '{') out += ',';
        out += json_string(std::string(kind.id)) + ":" + json_string(drawn->get("svg")->scalar);
      } catch (const pluss::Error&) {}   // a kind that cannot draw the sample simply has no thumbnail
    }
    return out + "}}";
  }();
  return cached;
}

// The sizes and limits the canvas lays itself out with; the editor and a shared page read the same ones.
std::string canvas_layout_json() {
  return "{\"columns\":" + std::to_string(EditorPolicy::canvas_columns) +
      ",\"drillLevels\":" + std::to_string(EditorPolicy::max_drill_levels) +
      ",\"minWidth\":" + std::to_string(EditorPolicy::min_plot_columns) +
      ",\"minHeight\":" + std::to_string(EditorPolicy::min_plot_height) +
      ",\"maxHeight\":" + std::to_string(EditorPolicy::max_plot_height) +
      ",\"limit\":" + std::to_string(EditorPolicy::max_visuals) +
      ",\"cardCells\":" + std::to_string(EditorPolicy::max_card_cells) +
      ",\"icons\":" + string_list_json(page_icon_names()) +
      ",\"slicer\":{\"listSeparator\":" + json_string(std::string(1, EditorPolicy::list_separator)) +
      ",\"rangeSeparator\":" + json_string(std::string(1, EditorPolicy::range_separator)) + "}}";
}

// What the canvas shows of one page: the picture or table of each plot as the page's slicers, picks and drill leave it, in the form
// the editor reads, so a shared page can draw the same canvas from it.
std::string Project::page_key(const ReportPage& page) const {
  const auto format = [](const NumberFormat& f) {
    return f.style + ',' + std::to_string(f.decimals) + ',' + (f.grouping ? 'g' : '-') + (f.negative_parentheses ? 'p' : '-') + ',' + f.currency + ',' + f.scale + ',' + (f.show_unit ? 'u' : '-');
  };
  std::string key = std::to_string(data_generation_) + '|' + std::to_string(pages_.size()) + '|' + page_spec_json(page, false, false);
  const auto add_map = [&](const auto& values) { for (const auto& [name, value] : values) key += name + '=' + value + ';'; key += '|'; };
  add_map(defaults_); add_map(parameters_); add_map(report_settings_); add_map(themes_);
  for (const auto& [name, value] : column_defaults_) key += name + '=' + value.aggregate + ',' + value.order + ';';
  const auto add_formats = [&](const NumberFormat& table, const std::map<std::string, NumberFormat>& columns) {
    key += format(table) + '|';
    for (const auto& [name, value] : columns) key += name + '=' + format(value) + ';';
  };
  if (page.table == table_name_) add_formats(table_format_, column_formats_);
  else if (const auto at = tables_.find(page.table); at != tables_.end()) add_formats(at->second.table_format, at->second.column_formats);
  // What is picked or drilled is not part of the page as saved, yet every plot shows it.
  if (page.pick) {
    key += "pick" + std::to_string(page.pick->visual) + page.pick->feature;
    for (const auto& value : page.pick->values) key += '\x1f' + value;
  }
  if (page.drill) {
    key += "drill" + std::to_string(page.drill->visual);
    for (const auto& step : page.drill->path) key += '\x1f' + step;
  }
  // A plot that hovers another page, or lists the sources of every page, depends on those pages too.
  for (const auto& visual : page.visuals) {
    if (visual.plot == "citation" || visual.plot == "bibliography") return key + pages_json();
    if (visual.tooltip.empty()) continue;
    for (const auto& other : pages_) if (other.name == visual.tooltip) key += page_spec_json(other, false, false);
  }
  return key;
}

std::string Project::page_view_json(std::size_t at_page) const {
  const auto& page = pages_.at(at_page);
  // What a page draws depends on the project as it stands, not on which card is selected: the parts are kept for as long as nothing the page
  // depends on changes, and choosing another card only puts them together again. An edit to one page leaves the kept pages of the others.
  const auto key = page_key(page);
  auto kept = kept_views_.find(at_page);
  if (kept == kept_views_.end() || kept->second.key != key || page.table.empty()) {
    auto drawn = draw_page_view(at_page);
    drawn.key = key;
    kept_bytes_ += drawn.bytes();
    if (kept != kept_views_.end()) { kept_bytes_ -= kept->second.bytes(); kept_views_.erase(kept); }
    kept = kept_views_.emplace(at_page, std::move(drawn)).first;
    // The pages looked at longest ago are let go when what is kept outgrows its share of memory; the open page always stays.
    while (kept_bytes_ > EditorPolicy::max_kept_view_bytes && kept_views_.size() > 1) {
      auto oldest = kept_views_.end();
      for (auto at = kept_views_.begin(); at != kept_views_.end(); ++at)
        if (at != kept && (oldest == kept_views_.end() || at->second.used < oldest->second.used)) oldest = at;
      kept_bytes_ -= oldest->second.bytes();
      kept_views_.erase(oldest);
    }
  }
  kept->second.used = ++kept_tick_;
  const auto& view = kept->second;
  std::string result = view.head;
  if (!view.parts.empty()) {
    const auto selected = std::min(page.selected, view.parts.size() - 1);
    result += "," + view.parts[selected] + ",\"others\":{";
    for (std::size_t i = 0; i < view.parts.size(); ++i) {
      if (i == selected) continue;
      if (result.back() != '{') result += ',';
      result += json_string(std::to_string(i)) + ":{" + view.parts[i] + "}";
    }
    result += "}";
  }
  return result + view.tail;
}

Project::PageView Project::draw_page_view(std::size_t at_page) const {
  // What this drawing learns about the tables is shared by its plots and dropped when it ends.
  struct Drawing { const Project& p; bool outer; explicit Drawing(const Project& q) : p(q), outer(!q.drawing_) { p.drawing_ = true; }
    ~Drawing() { if (outer) { p.drawing_ = false; p.cast_texts_.clear(); p.replayed_.clear(); } } } drawing{*this};
  const auto& page = pages_.at(at_page);
  ++pages_drawn_;
  PageView view;
  std::string& result = view.head;
  if (!page.table.empty()) {
    try {
      const auto& source = tables_.at(page.table);
      // Page filters run on a copy of the evaluated Nexus, outside the source pipeline.
      auto tables = page_tables(page);
      if (page.table != table_name_) {
        const auto input = tables.frame(page.table);
        result += ",\"fields\":{" + column_metadata(&input) + "," + linked_columns_json(page.table) + "}";
      }
      // Slicer choices come from the table before they filter it, so a choice never hides its own alternatives.
      result += ",\"slicerOptions\":" + slicer_options_json(tables.frame(page.table), page.slicers);
      auto filters = page.filters();
      for (auto& step : filters) step.value = resolve(step.value);
      const bool narrowed = std::any_of(filters.begin(), filters.end(), [](const auto& step) { return !step.value.empty(); });
      if (narrowed) tables = replay(std::move(tables), page.table, filters, linker());
      const auto& filtered = tables.frame(page.table);
      if (narrowed && !filtered.ncases()) throw pluss::Error("No rows match this page filter.");
      const auto resolved_settings = [&](const ReportPage&, const Visual& visual) {
        auto settings = plot_settings(page, visual);
        if (const auto at = settings.find("cfValue"); at != settings.end() && !at->second.empty()) at->second = resolve(at->second);
        return settings;
      };
      const auto render = [&](const Visual& visual, std::size_t at) {
        try {
          // Every plot but the one that was clicked shows only the picked categories.
          // A drilled plot shows only the rows of the values chosen above its level, and a selection made in a
          // drilled plot keeps those values for the other plots.
          std::optional<pluss::bundle::Nexus> picked;
          auto steps = drill_steps(page, at);
          if (page.pick && page.pick->visual != at) {
            std::string joined;
            for (const auto& value : page.pick->values) joined += (joined.empty() ? "" : std::string(1, EditorPolicy::list_separator)) + value;
            steps = drill_steps(page, page.pick->visual);
            steps.push_back(ProjectStep{0, StepKind::Filter, page.pick->feature, "text_in", joined});
          }
          if (!steps.empty()) {
            picked = replay(tables, page.table, steps, linker());
            if (!picked->frame(page.table).ncases()) throw pluss::Error("No rows match the selection in this plot.");
          }
          const auto& shownframe = picked ? picked->frame(page.table) : filtered;
          const auto& format = page.table == table_name_
              ? effective_format(table_format_, column_formats_, visual.measure)
              : effective_format(source.table_format, source.column_formats, visual.measure);
          const FormatOf format_of = [&](const std::string& column) {
            return page.table == table_name_ ? effective_format(table_format_, column_formats_, column)
                                             : effective_format(source.table_format, source.column_formats, column);
          };
          auto settings = resolved_settings(page, visual);
          if (visual.plot == "citation" || visual.plot == "bibliography") {
            // The sources of the project, in the order the pages and cards cite them; one source cited twice is listed once.
            std::vector<std::string> sources;
            std::size_t own = 0;
            for (const auto& other : pages_)
              for (std::size_t index = 0; index < other.visuals.size(); ++index) {
                if (other.visuals[index].plot != "citation") continue;
                const auto full = citation_full(resolved_settings(other, other.visuals[index]));
                auto found = std::find(sources.begin(), sources.end(), full);
                if (found == sources.end()) { sources.push_back(full); found = sources.end() - 1; }
                if (&other.visuals[index] == &visual) own = static_cast<std::size_t>(found - sources.begin()) + 1;
              }
            if (visual.plot == "citation") settings["citeNumber"] = std::to_string(own);
            else {
              std::vector<std::pair<std::size_t, std::string>> numbered;
              for (std::size_t i = 0; i < sources.size(); ++i) numbered.emplace_back(i + 1, sources[i]);
              if (setting(settings, "listOrder", "as cited") == "by author")
                std::stable_sort(numbered.begin(), numbered.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
              std::string entries;
              for (const auto& [number, text] : numbered) entries += (entries.empty() ? "" : "\n") + std::string("[") + std::to_string(number) + "] " + text;
              settings["listEntries"] = entries;
            }
          }
          if (visual.plot == "kpi" && reads_apart(page, visual)) {
            // The value itself may be a column of another table (written table.column): its statistic over that table's rows, narrowed in the same way.
            const auto aggregate = setting(settings, "kpiAggregate", "sum");
            if (aggregate == "distinct") throw pluss::Error("Count the values of a column of this table, or sum, average or count a column of another one");
            if (setting(settings, "kpiCompare", "target") == "previous") throw pluss::Error("A card that reads another table cannot also compare with the previous period");
            settings["kpiMeasureValue"] = number_text(linked_statistic(page, visual.measure, aggregate, filters));
          }
          if (visual.plot == "kpi") {
            // A card may divide by a column of another table (written table.column): its statistic over that table's rows, after the
            // page's choices are carried across the links to it.
            // A divisor of this table is also read from the table itself when the value comes from another one: the joined rows repeat its rows.
            const bool read_apart = settings.count("kpiMeasureValue") > 0;
            if (const auto divide = setting(settings, "kpiDivideBy", {});
                !divide.empty() && (read_apart || !foreign_table(divide, page.table, tables.names()).empty())) {
              if (setting(settings, "kpiCompare", "target") == "previous")
                throw pluss::Error("A card that divides by another table cannot also compare with the previous period");
              settings["kpiDivideValue"] = number_text(linked_statistic(page, divide.find('.') == std::string::npos ? page.table + "." + divide : divide, setting(settings, "kpiAggregate", "sum"), filters));
            }
          }
          // A card that compares with the previous period reads every period; the slicer of the period column only says which one is current.
          std::optional<pluss::bundle::Nexus> every;
          // A table that compares periods reads them all in the same way: its group column is the period.
          const bool kpi_periods = visual.plot == "kpi" && setting(settings, "kpiCompare", "target") == "previous";
          const bool table_delta = visual.plot == "table" && (setting(settings, "tableDelta", "false") == "true" || setting(settings, "tablePercent", "false") == "true");
          const bool table_periods = table_delta || (visual.plot == "table" && setting(settings, "tableCompare", "off") == "previous");
          // A plot that compares with the period before reads every period too, and draws the one before as a line.
          const bool plot_periods = !setting(settings, "comparePeriod", {}).empty() && plot_kind(visual.plot).family.aggregate;
          const auto period_column = kpi_periods ? setting(settings, "kpiPeriod", "") : table_delta ? setting(settings, "tablePeriod", "")
                                   : table_periods ? setting(settings, "tableGroup", "")
                                   : plot_periods ? setting(settings, "comparePeriod", "") : std::string();
          if ((kpi_periods || table_periods || plot_periods) && !picked && !period_column.empty()) {
            std::vector<ProjectStep> rest;
            for (const auto& step : filters) {
              if (step.feature == period_column && !step.value.empty()) settings["periodChosen"] = current_period(step.value);
              else rest.push_back(step);
            }
            every = rest.empty() ? page_tables(page) : replay(page_tables(page), page.table, rest, linker());
          }
          carry_levels(settings, visual);
          std::optional<operations::Frame> current_rows, earlier_rows;
          if (plot_periods && every) {
            auto rows = period_rows(every->frame(page.table), period_column, setting(settings, "periodChosen", {}));
            current_rows = std::move(rows.now);
            earlier_rows = std::move(rows.before);
          }
          // A plot whose columns are written table.column of a table the page does not reach draws from that table's own rows. The page's
          // choices narrow it where it has the column they name.
          std::optional<operations::Frame> apart_rows;
          std::string group_name = shown_group(page, at), measure_name = visual.measure, z_name = visual.z;
          if (visual.plot != "kpi" && reads_apart(page, visual)) {
            const auto owner = measure_name.substr(0, measure_name.find('.'));
            const auto bare = [&](std::string& name) { if (name.rfind(owner + ".", 0) == 0) name.erase(0, owner.size() + 1); };
            bare(group_name); bare(measure_name); bare(z_name);
            auto other = evaluated_tables(owner);
            const auto have = other.frame(owner).features();
            std::vector<ProjectStep> fit;
            for (const auto& step : filters)
              if (!step.value.empty() && std::find(have.begin(), have.end(), step.feature) != have.end()) fit.push_back(step);
            if (!fit.empty()) other = replay(std::move(other), owner, fit, linker());
            apart_rows = other.frame(owner);
            // The categories of a plot are text, as on the page's own table: a number is turned into its text.
            const auto& kind = plot_kind(visual.plot);
            if (!kind.family.bindless && !kind.family.single && !kind.family.numeric_x)
              for (const auto* name : {&group_name, &z_name}) {
                if (name->empty() || (name == &z_name && !(kind.has_z() && (kind.family.depth_label.empty() ? kind.is_grid() : !kind.family.depth_numeric)))) continue;
                const auto& have = apart_rows->features();
                if (std::find(have.begin(), have.end(), *name) == have.end()) continue;
                if (apart_rows->features(*name).kind() == pluss::table::ShelfKind::Series)
                  apart_rows = apart_rows->assign(*name, apart_rows->features(*name).cast().note());
              }
            if (!apart_rows->ncases()) throw pluss::Error("No rows match the page choices in " + owner);
          }
          auto summary = report_summary(apart_rows ? *apart_rows : current_rows ? *current_rows : every && !plot_periods ? every->frame(page.table) : shownframe, group_name, measure_name, z_name, format,
                                        visual.colour, plot_kind(visual.plot), settings, format_of, nullptr, nullptr, earlier_rows ? &*earlier_rows : nullptr);
          // Whether a click on a mark opens the next level (otherwise it selects).
          if (!visual.levels.empty() && summary.ends_with('}')) {
            const std::size_t depth = page.drill && page.drill->visual == at ? page.drill->path.size() : 0;
            summary.pop_back();
            summary += ",\"drillDown\":" + std::string(depth + 1 < visual.levels.size() ? "true" : "false");
            if (depth) {
              // The title names the level shown and the values chosen above it.
              std::string title = visual.measure + " by " + shown_group(page, at) + " (";
              for (std::size_t i = 0; i < depth; ++i) title += (i ? ", " : "") + page.drill->path[i];
              summary += ",\"caption\":" + json_string(title + ")");
            }
            summary += "}";
          }
          if (!visual.tooltip.empty() && summary.ends_with('}')) {
            summary.pop_back();
            summary += ",\"hover\":true}";
          }
          return "\"summary\":" + summary;
        } catch (const std::exception& error) {
          return "\"error\":" + json_string(error_text(error));
        }
      };
      for (std::size_t i = 0; i < page.visuals.size(); ++i) view.parts.push_back(render(page.visuals[i], i));
      std::string& tail = view.tail;
      if (page.drill) {
        tail += ",\"drill\":{\"visual\":" + std::to_string(page.drill->visual) + ",\"path\":[";
        for (std::size_t i = 0; i < page.drill->path.size(); ++i) tail += (i ? "," : "") + json_string(page.drill->path[i]);
        tail += "]}";
      }
      if (page.pick) {
        tail += ",\"pick\":{\"visual\":" + std::to_string(page.pick->visual) + ",\"feature\":" + json_string(page.pick->feature) + ",\"values\":[";
        for (std::size_t i = 0; i < page.pick->values.size(); ++i) tail += (i ? "," : "") + json_string(page.pick->values[i]);
        tail += "]}";
      }
    } catch (const std::exception& error) {
      view.parts.clear();
      view.tail = ",\"error\":" + json_string(error_text(error));
    }
  }
  return view;
}

std::string Project::report_json(bool active_only) const {
  const auto& page = pages_.at(active_page_);
  std::string result = "{\"defaults\":" + defaults_json() + ",\"report\":" + pages_json(true, active_only) +
      ",\"canUndo\":" + (undo_.empty() && report_undo_.empty() ? "false" : "true") + ",\"canRedo\":" + (redo_.empty() && report_redo_.empty() ? "false" : "true") +
      ",\"layout\":" + canvas_layout_json() + ",\"plots\":[";
  for (const auto& kind : plot_kinds) {
    if (result.back() != '[') result += ',';
    result += "{\"id\":" + json_string(kind.id) + ",\"label\":" + json_string(kind.label) +
              ",\"mark\":" + json_string(kind.mark) + ",\"family\":" + json_string(kind.family.label) + ",\"ribbon\":" + json_string(kind.family.ribbon) + ",\"description\":" + json_string(kind.description.empty() ? kind.family.description : kind.description) +
              ",\"xLabel\":" + json_string(kind.family.x_label) + ",\"yLabel\":" + json_string(kind.family.y_label) +
              ",\"numericX\":" + (kind.family.numeric_x ? "true" : "false") +
              ",\"dimensions\":" + std::to_string(static_cast<int>(kind.capabilities.dimensions)) +
              ",\"bindings\":[" + (kind.family.bindless ? std::string() : kind.family.single ? std::string() :
              "{\"name\":\"group\",\"label\":" + json_string(kind.family.x_label) +
              ",\"numeric\":" + (kind.family.numeric_x ? "true" : "false") + "},") +
              (kind.family.bindless ? std::string() : std::string("{\"name\":\"measure\",\"numeric\":") + (kind.card || kind.family.aggregate ? "false" : "true") + ",\"label\":" + json_string(kind.family.single ? kind.family.x_label : kind.family.y_label) + "}") +
              (kind.has_z() ? std::string(kind.family.bindless ? "" : ",") + "{\"name\":\"z\",\"numeric\":" + ((kind.family.depth_label.empty() ? kind.is_grid() : !kind.family.depth_numeric) ? "false" : "true") + ",\"label\":" + json_string(!kind.family.depth_label.empty() ? kind.family.depth_label : kind.is_grid() ? "Depth category" : "Z axis") + "}" : "") + "]" +
              ",\"styleSections\":[";
    for (const auto& section : charts::sections()) {
      if (!kind.capabilities.supports(section.requirement)) continue;
      if (result.back() != '[') result += ',';
      result += json_string(section.id);
    }
    result += "]}";
  }
  result += ']';
  result += page_view_json(active_page_);
  return result + "}";
}

void Project::format_chart(std::size_t index, std::string_view settings, std::string colour, std::string plot) {
  auto& page = pages_.at(active_page_);
  if (index != active_page_ || page.table.empty()) throw pluss::Error("Select a chart first");
  if (page.locked) throw pluss::Error("Unlock the page first");
  auto json = JsonReader(settings).parse();
  if (!json) throw pluss::Error("Invalid chart settings");
  if (!colour.empty()) (void)parse_colour(colour);
  auto& visual = page.visuals.at(page.selected);
  const auto inherited = charts::inherit(defaults_, page.defaults);
  const auto& kind = plot_kind(plot.empty() ? visual.plot : plot);
  if (!plot.empty()) {
    std::vector<std::string> as_category;
    if (!kind.family.bindless && !kind.family.single && !kind.family.numeric_x) { as_category.push_back(visual.group); if (kind.is_grid()) as_category.push_back(visual.z); }
    if (!reads_apart(page, visual)) validate_binding(page_tables(page, {}, as_category).frame(page.table), visual.group, visual.measure, visual.z, kind);
  }
  visual.settings = charts::validate(*json, kind.capabilities, &inherited);
  if (!colour.empty()) visual.colour = std::move(colour);
  if (!plot.empty()) visual.plot = std::move(plot);
}

void Project::move_page(std::size_t from, std::size_t to, bool copy) {
  if (from >= pages_.size() || to >= pages_.size() + (copy ? 1 : 0) || pages_[from].hidden)
    throw pluss::Error("Invalid page position");
  if (copy) {
    page_command("duplicate", from);
    from = active_page_;
  }
  const auto first = pages_.begin() + std::min(from, to);
  const auto last = pages_.begin() + std::max(from, to) + 1;
  if (from != to) std::rotate(first, from < to ? first + 1 : last - 1, last);
  active_page_ = to;
}

void Project::slicer(std::string_view action, std::size_t index, std::string feature, std::string value) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (page.table.empty()) throw pluss::Error("Add a visual to this page first");
  const auto at = std::find_if(page.slicers.begin(), page.slicers.end(),
                               [&](const auto& step) { return step.feature == feature; });
  if (action == "remove") {
    if (at == page.slicers.end()) throw pluss::Error("This column has no slicer");
    page.slicers.erase(at);
    return;
  }
  const auto frame = page_tables(page, {feature}).frame(page.table);
  using Kind = pluss::table::ShelfKind;
  if (action == "add") {
    if (at != page.slicers.end()) throw pluss::Error("This column already has a slicer");
    if (page.slicers.size() >= EditorPolicy::max_slicers) throw pluss::Error("Page slicer limit reached");
    const auto kind = frame.features(feature).kind();
    if (kind != Kind::Note && kind != Kind::Series && kind != Kind::Timeline) throw pluss::Error("Choose a text, numeric or date column");
    // A number column is a range unless the caller asks for its values as a list (years, quarters, codes).
    const char* relation = kind == Kind::Note || (kind == Kind::Series && value == "list") ? "text_in" : kind == Kind::Timeline ? "date_range" : "range";
    slicer_options_json(frame, {{0, StepKind::Filter, feature, relation, {}}});
    page.slicers.push_back({0, StepKind::Filter, std::move(feature), relation, {}});
    return;
  }
  if (action != "set") throw pluss::Error("Unknown slicer command");
  if (at == page.slicers.end()) throw pluss::Error("This column has no slicer");
  ProjectStep next = *at;
  next.value = std::move(value);
  (void)replay(page_tables(page, {next.feature}), page.table, std::span(&next, 1), linker());
  *at = std::move(next);
  if (report_flag("resetOnSlicer")) { page.pick.reset(); page.drill.reset(); }
}

void Project::pick(std::size_t index, std::size_t visual, std::string value, std::string_view mode) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (mode == "clear") { page.pick.reset(); return; }
  if (mode != "set" && mode != "toggle") throw pluss::Error("Unknown selection command");
  if (!report_flag("crossFilter")) throw pluss::Error("Cross-filter is off. Turn it on under Settings, Report.");
  if (visual >= page.visuals.size()) throw pluss::Error("Choose a plot on this page");
  const auto& source = page.visuals[visual];
  if (!plot_kind(source.plot).family.aggregate) throw pluss::Error("Choose a bar, column or pie plot to filter the others");
  if (value.empty()) throw pluss::Error("Choose a category");
  const auto frame = page_tables(page).frame(page.table);
  const auto group = shown_group(page, visual);
  if (frame.features(group).kind() != pluss::table::ShelfKind::Note)
    throw pluss::Error("Group the plot by a text column to filter the others");
  ReportPage::Pick next = page.pick && page.pick->visual == visual && page.pick->feature == group
      ? *page.pick : ReportPage::Pick{visual, group, {}};
  const auto at = std::find(next.values.begin(), next.values.end(), value);
  if (mode == "toggle") {
    if (at != next.values.end()) next.values.erase(at); else next.values.push_back(std::move(value));
  } else if (at != next.values.end() && next.values.size() == 1) {
    next.values.clear();   // choosing the only picked category again lets go of it
  } else {
    next.values = {std::move(value)};
  }
  if (next.values.empty()) page.pick.reset(); else page.pick = std::move(next);
}

// The tables of the project as they stand after their steps, with the project's links declared on a Nexus, so that Nexus follows the
// links (path, plan, pull) and the editor does not route by itself. "replaced" swaps in a table that is already evaluated or marked.
pluss::bundle::Nexus Project::linked_nexus(const std::map<std::string, pluss::table::DataFrame>& replaced) const {
  std::map<std::string, pluss::table::DataFrame> frames = replaced;
  for (const auto& relation : relations_)
    for (const auto* name : {&relation.left, &relation.right})
      if (!frames.contains(*name) && tables_.contains(*name)) frames.emplace(*name, evaluated_tables(*name).frame(*name));
  std::vector<pluss::relational::Relationship> declared;
  for (const auto& relation : relations_) {
    if (!frames.contains(relation.left) || !frames.contains(relation.right)) continue;
    align_key_types(frames.at(relation.left), frames.at(relation.right), {{relation.left_key, relation.right_key}});
    pluss::relational::Relationship link;
    link.name = relation.left + "." + relation.left_key + ">" + relation.right + "." + relation.right_key;
    link.left_table = relation.left;
    link.right_table = relation.right;
    link.keys = {{relation.left_key, relation.right_key}};
    if (std::none_of(declared.begin(), declared.end(), [&](const auto& other) { return other.name == link.name; })) declared.push_back(std::move(link));   // the same link declared twice is one link
  }
  pluss::bundle::Nexus nexus(std::vector<std::pair<std::string, pluss::table::DataFrame>>(frames.begin(), frames.end()));
  for (auto& link : declared) nexus = nexus.add_relationship(link);
  return nexus;
}

// The rows of a table that a step keeps, as a 1 and 0 for each row.
static std::vector<char> rows_kept(const pluss::table::DataFrame& frame, const ProjectStep& step) {
  const auto count = static_cast<std::size_t>(frame.ncases());
  std::vector<double> index(count);
  std::iota(index.begin(), index.end(), 0.0);
  const auto marked = frame.assign("__row", pluss::table::Shelf(pluss::make_series(std::move(index))));
  std::vector<char> kept(count, 0);
  const auto left = apply_step(marked, step);
  if (left.ncases()) for (const double row : left.features("__row").as_series().items<double>()) kept[static_cast<std::size_t>(row)] = 1;
  return kept;
}

// The statistic of table.column over the rows of that table that the page's choices leave. A choice made on a column of a linked table
// (a slicer on a dimension) marks the rows of that table it keeps, and Nexus carries the mark to this table along the links; a choice on
// a column of the page's own table narrows this one only where it has a column of the same name.
double Project::linked_statistic(const ReportPage& page, const std::string& name, std::string_view aggregate, const std::vector<ProjectStep>& filters) const {
  const auto dot = name.find('.');
  const std::string table = name.substr(0, dot), column = name.substr(dot + 1);
  const auto frame = evaluated_tables(table).frame(table);
  const auto& have = frame.features();
  if (std::find(have.begin(), have.end(), column) == have.end()) throw pluss::Error(table + " has no column " + column);
  if (frame.features(column).kind() != pluss::table::ShelfKind::Series) throw pluss::Error("Divide by a numeric column");
  const auto count = static_cast<std::size_t>(frame.ncases());
  std::vector<char> keep(count, 1);
  const auto both = [&](const std::vector<char>& rows) { for (std::size_t i = 0; i < count; ++i) keep[i] = keep[i] && rows[i]; };
  for (const auto& step : filters) {
    if (step.value.empty()) continue;
    const auto cut = step.feature.find('.');
    if (cut == std::string::npos) {
      if (std::find(have.begin(), have.end(), step.feature) != have.end()) both(rows_kept(frame, step));
      continue;
    }
    const std::string owner = step.feature.substr(0, cut);
    auto own = step;
    own.feature = step.feature.substr(cut + 1);
    if (owner == table) { both(rows_kept(frame, own)); continue; }
    if (!tables_.contains(owner)) continue;
    const auto dimension = evaluated_tables(owner).frame(owner);
    const auto marks = rows_kept(dimension, own);
    std::vector<double> flags(marks.begin(), marks.end());
    const auto reached = linked_nexus({{table, frame}, {owner, dimension}}).reach(table, owner, pluss::make_series(std::move(flags)));
    std::vector<char> rows(count);
    const auto onward = reached.to(pluss::ScalarType::Float64).items<double>();
    for (std::size_t i = 0; i < count; ++i) rows[i] = onward[i] > 0.5;
    both(rows);
  }
  const auto values = frame.features(column).astype(pluss::ScalarType::Float64).as_series().items<double>();
  std::vector<double> chosen;
  chosen.reserve(count);
  for (std::size_t i = 0; i < count; ++i) if (keep[i] && !std::isnan(values[i])) chosen.push_back(values[i]);
  if (chosen.empty()) return std::numeric_limits<double>::quiet_NaN();
  return aggregate_of(pluss::make_series(std::move(chosen)), aggregate);
}

pluss::table::DataFrame Project::link_columns(pluss::table::DataFrame frame, const std::string& table, const LinkedColumns& wanted) const {
  if (wanted.empty()) return frame;
  if (!linking_.insert(table).second) throw pluss::Error("The columns of " + table + " are read from a table that reads them back. Remove one of the two.");
  struct Release { std::set<std::string>& set; const std::string& name; ~Release() { set.erase(name); } } release{linking_, table};
    // A linked table may be several links away: the shortest chain of links from the page's table is followed, and every
  // table on the way is joined on once, carrying the columns that the next link and the plots need.
  struct Hop { std::string table, from, from_key, key; };
  const auto route = [&](const std::string& target) {
    std::map<std::string, Hop> reached;   // table -> the hop that first reached it
    std::vector<std::string> queue{table};
    for (std::size_t at = 0; at < queue.size() && !reached.contains(target); ++at) {
      const std::string here = queue[at];
      for (const auto& relation : relations_) {
        // Only a link followed from its many side to its one side keeps the rows of the page's table as they are; the other way
        // repeats each row once for every match, so a column there is read as a statistic of its own table instead.
        if (relation.left != here) continue;
        const auto& next = relation.right;
        if (next == table || reached.contains(next)) continue;
        reached[next] = Hop{next, here, relation.left_key, relation.right_key};
        queue.push_back(next);
      }
    }
    if (!reached.contains(target)) throw pluss::Error("There is no chain of links from " + table + " to " + target + ", each followed from its many side to its one side. Add one in Relations; a card can still read a column of a table that links to this one.");
    std::vector<Hop> hops;
    for (auto at = reached.at(target);; at = reached.at(at.from)) {
      hops.insert(hops.begin(), at);
      if (at.from == table) break;
    }
    return hops;
  };
  std::map<std::string, std::set<std::string>> needed;   // table -> the columns taken from it
  std::vector<Hop> order;
  std::set<std::string> joined{table};
  for (const auto& [table, columns] : wanted) {
    needed[table].insert(columns.begin(), columns.end());
    for (const auto& hop : route(table)) {
      needed[hop.table].insert(hop.key);
      if (hop.from != table) needed[hop.from].insert(hop.from_key);
      if (joined.insert(hop.table).second) order.push_back(hop);
    }
  }
  for (const auto& hop : order) {
    const auto other = evaluated_tables(hop.table).frame(hop.table);
    const auto& have = other.features();
    std::vector<std::string> take;
    for (const auto& column : needed.at(hop.table)) {
      if (std::find(have.begin(), have.end(), column) == have.end()) throw pluss::Error(hop.table + " has no column " + column);
      take.push_back(column);
    }
    auto right = other.features(take);
    for (const auto& column : take) right = right.rename(column, hop.table + "." + column);
    pluss::relational::JoinSpec spec;
    spec.keys = {{hop.from == table ? hop.from_key : hop.from + "." + hop.from_key, hop.table + "." + hop.key}};
    // Keys that are numbers of different types (a whole number and a decimal) are compared as decimals.
    {
      const auto& [left_name, right_name] = spec.keys.front();
      const auto left_key = frame.features(left_name), right_key = right.features(right_name);
      if (left_key.kind() == pluss::table::ShelfKind::Series && right_key.kind() == pluss::table::ShelfKind::Series &&
          left_key.as_series().scalar_type() != right_key.as_series().scalar_type()) {
        frame = frame.assign(left_name, left_key.astype(pluss::ScalarType::Float64));
        right = right.assign(right_name, right_key.astype(pluss::ScalarType::Float64));
      }
    }
    spec.how = pluss::relational::JoinHow::Left;
    spec.right_suffix = EditorPolicy::joined_column_suffix;
    const pluss::bundle::Nexus pair({{table, frame}, {hop.table, right}});
    frame = pair.join(table, hop.table, spec);
  }
  return frame;
}

std::function<pluss::table::DataFrame(const pluss::table::DataFrame&, const std::string&, const Project::LinkedColumns&)> Project::linker() const {
  return [this](const pluss::table::DataFrame& frame, const std::string& table, const LinkedColumns& wanted) { return link_columns(frame, table, wanted); };
}

pluss::bundle::Nexus Project::page_tables(const ReportPage& page, const std::vector<std::string>& extra, const std::vector<std::string>& categories) const {
  auto tables = evaluated_tables(page.table);
  std::vector<std::string> names = extra;
  for (const auto& visual : page.visuals) { const bool apart = reads_apart(page, visual); if (!apart) { names.push_back(visual.group); names.push_back(visual.measure); names.push_back(visual.z); } names.insert(names.end(), visual.levels.begin(), visual.levels.end()); }
  // A card that names the leader reads that column, which can sit in a linked table.
  for (const auto& visual : page.visuals)
    if (visual.plot == "kpi") if (const auto leader = setting(plot_settings(page, visual, false), "kpiTop", {}); !leader.empty()) names.push_back(leader);
  // A table that gives one row to each value of a column reads that column, which can sit in a linked table.
  for (const auto& visual : page.visuals)
    if (visual.plot == "table") for (const char* key : {"tableGroup", "tableGroup2"}) if (const auto rows = setting(plot_settings(page, visual, false), key, {}); !rows.empty()) names.push_back(rows);
  for (const auto& step : page.filters()) names.push_back(step.feature);
  std::map<std::string, std::vector<std::string>> wanted;   // linked table -> the columns taken from it
  const auto base = tables.frame(page.table);
  for (const auto& name : names) {
    const auto dot = name.find('.');
    if (dot == std::string::npos) continue;
    const auto table = name.substr(0, dot);
    if (table == page.table || !tables_.contains(table)) continue;
    const auto& base_names = base.features();
    if (std::find(base_names.begin(), base_names.end(), name) != base_names.end()) continue;
    auto& list = wanted[table];
    if (std::find(list.begin(), list.end(), name.substr(dot + 1)) == list.end()) list.push_back(name.substr(dot + 1));
  }
  auto frame = link_columns(base, page.table, wanted);
  std::vector<std::string> as_text = categories;
  bool converted = false;
  for (const auto& visual : page.visuals) {
    const auto& kind = plot_kind(visual.plot);
    if (!kind.family.bindless && !kind.family.single && !kind.family.numeric_x) {
      as_text.push_back(visual.group);
      if (kind.is_grid()) as_text.push_back(visual.z);
    }
    as_text.insert(as_text.end(), visual.levels.begin(), visual.levels.end());
  }
  for (const auto& name : as_text) {
    const auto& have = frame.features();
    if (name.empty() || std::find(have.begin(), have.end(), name) == have.end()) continue;
    const auto kind = frame.features(name).kind();
    if (kind != pluss::table::ShelfKind::Note && kind != pluss::table::ShelfKind::Series && kind != pluss::table::ShelfKind::Timeline) continue;
    if (kind != pluss::table::ShelfKind::Note) {
      // The text of a column is the same for every plot of one drawing, so a column is turned into text once.
      const auto key = page.table + '\x1f' + name;
      auto at = drawing_ ? cast_texts_.find(key) : cast_texts_.end();
      if (at == cast_texts_.end()) at = cast_texts_.emplace(key, std::make_shared<pluss::table::Shelf>(frame.features(name).cast().note())).first;
      frame = frame.assign(name, *at->second);
      if (!drawing_) cast_texts_.clear();
      converted = true;
    }
  }
  if (wanted.empty() && !converted) return tables;
  return tables.drop({page.table}).inject(page.table, frame);
}

// The column a plot groups by now: its first level, or the level it has been drilled to.
std::string Project::shown_group(const ReportPage& page, std::size_t visual) {
  const auto& source = page.visuals.at(visual);
  if (source.levels.empty()) return source.group;
  const std::size_t depth = page.drill && page.drill->visual == visual ? page.drill->path.size() : 0;
  return source.levels.at(std::min(depth, source.levels.size() - 1));
}

// The rows a drilled plot stands for: each value chosen above its level.
std::vector<ProjectStep> Project::drill_steps(const ReportPage& page, std::size_t visual) {
  std::vector<ProjectStep> steps;
  if (!page.drill || page.drill->visual != visual) return steps;
  const auto& levels = page.visuals.at(visual).levels;
  for (std::size_t i = 0; i < page.drill->path.size() && i < levels.size(); ++i)
    steps.push_back(ProjectStep{0, StepKind::Filter, levels[i], "text_eq", page.drill->path[i]});
  return steps;
}

void Project::set_levels(std::size_t index, std::size_t visual, std::vector<std::string> levels) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (visual >= page.visuals.size()) throw pluss::Error("Choose a plot on this page");
  page.pick.reset();
  page.drill.reset();
  if (levels.empty()) { page.visuals[visual].levels.clear(); return; }
  if (levels.size() < 2) throw pluss::Error("Choose at least two levels");
  if (levels.size() > EditorPolicy::max_drill_levels) throw pluss::Error("Too many drill levels");
  if (const auto& kind = plot_kind(page.visuals[visual].plot); !kind.family.aggregate && !kind.capabilities.tree && !kind.capabilities.influence)
    throw pluss::Error("Choose a bar, column, pie, tree or key influencers plot to open into levels");
  const auto frame = page_tables(page, levels, levels).frame(page.table);
  for (std::size_t i = 0; i < levels.size(); ++i) {
    if (std::count(levels.begin(), levels.end(), levels[i]) > 1) throw pluss::Error("Each level must be a different column");
    if (frame.features(levels[i]).kind() != pluss::table::ShelfKind::Note)
      throw pluss::Error(levels[i] + " cannot be used as a category");
  }
  page.visuals[visual].group = levels.front();
  page.visuals[visual].levels = std::move(levels);
}

void Project::drill(std::size_t index, std::size_t visual, std::string value, std::string_view mode) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (visual >= page.visuals.size()) throw pluss::Error("Choose a plot on this page");
  const auto& levels = page.visuals[visual].levels;
  if (levels.empty()) throw pluss::Error("Set drill levels for this plot first");
  if (mode == "down" && !report_flag("drillClick")) throw pluss::Error("Drill on click is off. Turn it on under Settings, Report.");
  page.pick.reset();
  if (mode == "reset") { page.drill.reset(); return; }
  ReportPage::Drill next = page.drill && page.drill->visual == visual ? *page.drill : ReportPage::Drill{visual, {}};
  if (mode == "up") {
    if (!next.path.empty()) next.path.pop_back();
  } else if (mode == "down") {
    if (next.path.size() + 1 >= levels.size()) throw pluss::Error("This is the last level");
    if (value.empty()) throw pluss::Error("Choose a category");
    next.path.push_back(std::move(value));
  } else throw pluss::Error("Unknown drill command");
  if (next.path.empty()) page.drill.reset(); else page.drill = std::move(next);
}

void Project::set_tooltip(std::size_t index, std::size_t visual, std::string tooltip_page) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (visual >= page.visuals.size()) throw pluss::Error("Choose a plot on this page");
  if (!tooltip_page.empty()) {
    const auto at = std::find_if(pages_.begin(), pages_.end(), [&](const auto& other) { return other.name == tooltip_page; });
    if (at == pages_.end() || &*at == &page) throw pluss::Error("Choose another page of this project");
    if (at->table != page.table) throw pluss::Error("The hover page must use the same table as this page");
  }
  page.visuals[visual].tooltip = std::move(tooltip_page);
}

// The hover page drawn for one mark: its plots over the rows of that category, inside the filters of the page it came from.
std::string Project::tooltip_json(std::size_t index, std::size_t visual, std::string value) const {
  if (!report_flag("hoverPages")) throw pluss::Error("Hover pages are off. Turn them on under Settings, Report.");
  const auto& page = pages_.at(index);
  if (visual >= page.visuals.size()) throw pluss::Error("Choose a plot on this page");
  const auto& source = page.visuals[visual];
  const auto target = std::find_if(pages_.begin(), pages_.end(), [&](const auto& other) { return other.name == source.tooltip; });
  if (source.tooltip.empty() || target == pages_.end()) throw pluss::Error("This plot has no hover page");
  auto steps = page.filters();
  for (const auto& step : target->filters()) steps.push_back(step);
  for (auto& step : steps) step.value = resolve(step.value);
  for (auto& step : drill_steps(page, visual)) steps.push_back(std::move(step));
  steps.push_back(ProjectStep{0, StepKind::Filter, shown_group(page, visual), "text_in", std::move(value)});
  // The hover page draws its own columns from the rows of this mark, so the page's table carries them too.
  std::vector<std::string> hover_columns, hover_categories;
  for (const auto& drawn : target->visuals) {
    for (const auto* name : {&drawn.group, &drawn.measure, &drawn.z}) if (!name->empty()) hover_columns.push_back(*name);
    if (!drawn.group.empty() && drawn.plot != "kpi" && drawn.plot != "table") hover_categories.push_back(drawn.group);
  }
  const auto tables = replay(page_tables(page, hover_columns, hover_categories), page.table, steps, linker());
  if (!tables.frame(page.table).ncases()) throw pluss::Error("No rows for this mark.");
  const auto& workspace = tables_.at(page.table);
  const FormatOf format_of = [&](const std::string& column) {
    return page.table == table_name_ ? effective_format(table_format_, column_formats_, column)
                                     : effective_format(workspace.table_format, workspace.column_formats, column);
  };
  std::string out = "{\"title\":" + json_string(target->name) + ",\"plots\":[";
  std::size_t shown = 0;
  for (const auto& visual_on_target : target->visuals) {
    if (shown >= EditorPolicy::max_hover_plots) break;
    try {
      const auto summary = report_summary(tables.frame(page.table), visual_on_target.group, visual_on_target.measure, visual_on_target.z,
                                          format_of(visual_on_target.measure), visual_on_target.colour, plot_kind(visual_on_target.plot),
                                          plot_settings(*target, visual_on_target), format_of);
      out += (shown ? "," : "") + summary;
      ++shown;
    } catch (const std::exception&) { /* a plot that cannot draw for these rows is left out of the hover */ }
  }
  return out + "]}";
}

void Project::bookmark(std::size_t index, std::string_view mode, std::string name) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  const auto at = std::find_if(page.bookmarks.begin(), page.bookmarks.end(), [&](const auto& mark) { return mark.name == name; });
  if (mode == "remove") {
    if (at == page.bookmarks.end()) throw pluss::Error("There is no bookmark " + name);
    page.bookmarks.erase(at);
  } else if (mode == "apply") {
    if (at == page.bookmarks.end()) throw pluss::Error("There is no bookmark " + name);
    page.filter = at->filter;
    page.slicers = at->slicers;
    page.pick = at->pick;
    page.drill = at->drill;
  } else if (mode == "save") {
    if (name.empty() || name.size() > EditorPolicy::max_name_length) throw pluss::Error("Give the bookmark a short name");
    ReportPage::Bookmark mark{name, page.filter, page.slicers, page.pick, page.drill};
    if (at != page.bookmarks.end()) *at = std::move(mark);
    else if (page.bookmarks.size() >= EditorPolicy::max_bookmarks) throw pluss::Error("Page bookmark limit reached");
    else page.bookmarks.push_back(std::move(mark));
  } else throw pluss::Error("Unknown bookmark command");
}

namespace {
// A list of names as a JSON array of strings.
std::string strings_json(const std::vector<std::string>& names) {
  std::string out = "[";
  for (std::size_t i = 0; i < names.size(); ++i) out += (i ? "," : "") + json_string(names[i]);
  return out + "]";
}
}  // namespace

std::string Project::resolve(std::string value) const {
  if (value.size() > 1 && value.front() == '@') {
    const auto found = parameters_.find(value.substr(1));
    if (found == parameters_.end()) throw pluss::Error("There is no parameter " + value.substr(1));
    return found->second;
  }
  return value;
}

void Project::parameter(std::string_view mode, std::string name, std::string value) {
  const bool valid = !name.empty() && name.size() <= EditorPolicy::max_name_length && !std::isdigit(static_cast<unsigned char>(name.front())) &&
                     std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isalnum(c) || c == '_'; });
  if (!valid) throw pluss::Error("A parameter name uses letters, numbers and _");
  if (mode == "remove") {
    if (!parameters_.erase(name)) throw pluss::Error("There is no parameter " + name);
    parameter_specs_.erase(name);
    for (auto& page : pages_) for (auto& visual : page.visuals) for (auto at = visual.bind.begin(); at != visual.bind.end();) at = at->second == name ? visual.bind.erase(at) : std::next(at);
    return;
  }
  if (mode != "set") throw pluss::Error("Unknown parameter command");
  if (value.empty()) throw pluss::Error("Give the parameter a value");
  if (!parameters_.contains(name) && parameters_.size() >= EditorPolicy::max_parameters) throw pluss::Error("Parameter limit reached");
  if (const auto spec = parameter_specs_.find(name); spec != parameter_specs_.end()) {
    if (spec->second.kind == "choice" && std::find(spec->second.options.begin(), spec->second.options.end(), value) == spec->second.options.end())
      throw pluss::Error("Choose one of the listed options");
    if (spec->second.kind == "number") {
      double number = 0;
      if (!parse_number(value, number) || number < spec->second.low || number > spec->second.high)
        throw pluss::Error("Choose a number from " + std::to_string(spec->second.low) + " to " + std::to_string(spec->second.high));
    }
  }
  parameters_[name] = std::move(value);
  apply_bindings(name);
}

void Project::define_parameter(std::string name, std::string kind, std::string options, std::string low, std::string high, std::string step, std::string value) {
  const auto number = [](const std::string& text, double fallback) {
    if (text.empty()) return fallback;
    double v = 0;
    if (!parse_number(text, v)) throw pluss::Error("Write the range of a number parameter as numbers");
    return v;
  };
  if (kind != "number" && kind != "choice") throw pluss::Error("A parameter is a number or a choice");
  ParameterSpec spec{kind};
  if (kind == "choice") {
    std::string item;
    std::istringstream in(options);
    while (std::getline(in, item, ',')) {
      const auto first = item.find_first_not_of(' '), last = item.find_last_not_of(' ');
      if (first != std::string::npos) spec.options.push_back(item.substr(first, last - first + 1));
    }
    if (spec.options.size() < 2) throw pluss::Error("List at least two options, separated by commas");
    if (value.empty()) value = spec.options.front();
  } else {
    spec.low = number(low, 0.0); spec.high = number(high, 100.0); spec.step = number(step, 1.0);
    if (!(spec.high > spec.low) || !(spec.step > 0)) throw pluss::Error("A number parameter needs a range with a larger end and a positive step");
    if (value.empty()) value = number(low, 0.0) == spec.low ? std::to_string(spec.low) : value;
  }
  const bool existed = parameters_.contains(name);
  const auto before = existed ? parameters_.at(name) : std::string();
  const auto old_spec = parameter_specs_.contains(name) ? std::optional<ParameterSpec>(parameter_specs_.at(name)) : std::nullopt;
  parameter_specs_.erase(name);
  try {
    parameter("set", name, "placeholder");   // checks the name and the limit
    parameter_specs_[name] = std::move(spec);
    parameter("set", name, value);
  } catch (...) {   // a refused definition leaves the project as it was
    parameter_specs_.erase(name);
    if (old_spec) parameter_specs_[name] = *old_spec;
    if (existed) parameters_[name] = before; else parameters_.erase(name);
    throw;
  }
}

void Project::apply_bindings(const std::string& name) {
  const auto value = parameters_.at(name);
  for (auto& page : pages_)
    for (auto& visual : page.visuals)
      for (const auto& [field, bound] : visual.bind)
        if (bound == name) (field == "group" ? visual.group : field == "measure" ? visual.measure : visual.z) = value;
}

void Project::page_heading(std::size_t index, std::string text) {
  if (index >= pages_.size()) throw pluss::Error("Unknown report page");
  if (text.size() > EditorPolicy::max_heading_length) throw pluss::Error("The heading is too long");
  pages_[index].heading = std::move(text);
}

void Project::page_link(std::size_t index, std::string_view mode, std::string label, std::string target, std::string carry, std::string icon) {
  if (index >= pages_.size()) throw pluss::Error("Unknown report page");
  auto& page = pages_[index];
  if (mode == "remove") {
    const auto at = std::find_if(page.links.begin(), page.links.end(), [&](const auto& link) { return link.label == label && (!label.empty() || link.target == target); });
    if (at == page.links.end()) throw pluss::Error("There is no button " + label);
    page.links.erase(at);
    return;
  }
  if (mode != "add") throw pluss::Error("Unknown button command");
  // A rule without a name has no button: it only carries a column's picked value when the page is opened from its tab.
  if (label.size() > EditorPolicy::max_name_length || (label.empty() && carry.empty())) throw pluss::Error("Give the button a short name");
  if (std::none_of(pages_.begin(), pages_.end(), [&](const auto& other) { return other.name == target; })) throw pluss::Error("Choose a page to open");
  if (target == page.name) throw pluss::Error("A button opens another page");
  if (!icon.empty() && !page_icons().contains(icon)) throw pluss::Error("Choose an icon from the list");
  if (!icon.empty() && label.empty()) throw pluss::Error("Give the button a short name, which an icon alone does not replace");
  if (std::any_of(page.links.begin(), page.links.end(), [&](const auto& link) { return link.label == label && (!label.empty() || link.target == target); })) throw pluss::Error("This page already has a button named " + label);
  if (page.links.size() >= EditorPolicy::max_page_links) throw pluss::Error("Button limit reached");
  const auto& other = *std::find_if(pages_.begin(), pages_.end(), [&](const auto& candidate) { return candidate.name == target; });
  if (!carry.empty() && !other.table.empty()) {   // the column must exist in the table of the page that is opened, where the value is applied
    const auto names = page_tables(other, {}, {}).frame(other.table).features();
    if (std::find(names.begin(), names.end(), carry) == names.end()) throw pluss::Error("The page " + target + " has no column " + carry);
  }
  page.links.push_back({std::move(label), std::move(target), std::move(carry), std::move(icon)});
}

void Project::bind_parameter(std::size_t index, std::string name, std::string field) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (page.visuals.empty()) throw pluss::Error("Select a plot first");
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (field != "group" && field != "measure" && field != "z") throw pluss::Error("A parameter sets the grouping, the value or the depth of a plot");
  auto& visual = page.visuals.at(page.selected);
  if (name.empty()) { visual.bind.erase(field); return; }
  const auto spec = parameter_specs_.find(name);
  if (spec == parameter_specs_.end() || spec->second.kind != "choice") throw pluss::Error("Choose a parameter that offers a list of columns");
  visual.bind[field] = name;
  apply_bindings(name);
}

namespace {
// The report settings and their values: a switch, or a month. The first value is the default.
const std::map<std::string, std::vector<std::string>> report_setting_values = {
  {"crossFilter", {"true", "false"}}, {"shareHint", {"true", "false"}}, {"drillClick", {"true", "false"}}, {"hoverPages", {"true", "false"}}, {"resetOnSlicer", {"true", "false"}},
  {"layout", {"top", "side", "right", "sidenav", "navbar"}}, {"theme", {"Navy", "Plum", "Teal", "Slate", "Forest", "Crimson", "Amber", "Violet", "Graphite"}},
  {"cardPadding", {"normal", "compact", "none"}}, {"canvasShape", {"5:4", "4:3", "3:2", "16:10", "16:9", "1:1"}}, {"fiscalStart", {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}}};
}

void Project::report_setting(const std::string& key, const std::string& value) {
  // A colour of the shared report: a #rrggbb value, or empty to use the colour of the theme.
  if (key == "headerColour" || key == "panelColour" || key == "accentColour") {
    const auto hex = [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; };
    if (!value.empty() && !(value.size() == 7 && value[0] == '#' && std::all_of(value.begin() + 1, value.end(), hex))) throw pluss::Error("Give the colour as #rrggbb");
    if (value.empty()) report_settings_.erase(key); else report_settings_[key] = value;
    return;
  }
  const auto known = report_setting_values.find(key);
  if (known == report_setting_values.end()) throw pluss::Error("Unknown report setting");
  if (std::find(known->second.begin(), known->second.end(), value) == known->second.end()) throw pluss::Error("Unknown value for " + key);
  if (value == known->second.front()) report_settings_.erase(key); else report_settings_[key] = value;
}

// The shape of the canvas stage, width over height, from the report setting "5:4" (its first value, the default).
double Project::canvas_ratio() const {
  const auto found = report_settings_.find("canvasShape");
  const std::string shape = found == report_settings_.end() ? report_setting_values.at("canvasShape").front() : found->second;
  const auto colon = shape.find(':');
  return std::stod(shape.substr(0, colon)) / std::stod(shape.substr(colon + 1));
}

bool Project::report_flag(const std::string& key) const {
  const auto found = report_settings_.find(key);
  return (found == report_settings_.end() ? report_setting_values.at(key).front() : found->second) == "true";
}

std::string Project::report_settings_json() const {
  std::map<std::string, std::string> all;
  for (const auto& [key, values] : report_setting_values) {
    const auto found = report_settings_.find(key);
    all[key] = found == report_settings_.end() ? values.front() : found->second;
  }
  std::string themes = "{";
  for (const auto& [name, settings] : themes_) themes += (themes.size() > 1 ? "," : "") + json_string(name) + ":" + settings;
  std::string columns = "{";
  for (const auto& [name, entry] : column_defaults_)
    columns += (columns.size() > 1 ? "," : "") + json_string(name) + ":{\"aggregate\":" + json_string(entry.aggregate) + ",\"order\":" + json_string(entry.order) + "}";
  return "\"settings\":" + pluss::bi::detail::json_object({all.begin(), all.end()}) + ",\"themes\":" + themes + "},\"columnDefaults\":" + columns + "}";
}

void Project::theme(std::string_view mode, std::string name, std::string settings) {
  if (name.empty() || name.size() > EditorPolicy::max_name_length) throw pluss::Error("Give the theme a short name");
  if (mode == "remove") { if (!themes_.erase(name)) throw pluss::Error("There is no theme " + name); return; }
  if (mode != "save") throw pluss::Error("Unknown theme command");
  if (!themes_.contains(name) && themes_.size() >= EditorPolicy::max_themes) throw pluss::Error("Theme limit reached");
  const auto json = JsonReader(settings).parse();
  if (!json) throw pluss::Error("Invalid theme");
  const auto valid = charts::validate_defaults(*json);
  themes_[name] = pluss::bi::detail::json_object({valid.begin(), valid.end()});
}

void Project::column_default(std::string_view mode, std::string column, std::string aggregate, std::string order) {
  if (column.empty()) throw pluss::Error("Choose a column");
  if (mode == "remove") { if (!column_defaults_.erase(column)) throw pluss::Error(column + " has no defaults"); return; }
  if (mode != "set") throw pluss::Error("Unknown column default command");
  const std::set<std::string> statistics{"", "sum", "mean", "median", "min", "max", "count", "distinct"}, orders{"", "data", "name", "largest", "smallest"};
  if (!statistics.contains(aggregate) || !orders.contains(order)) throw pluss::Error("Unknown column default");
  if (aggregate.empty() && order.empty()) throw pluss::Error("Choose a statistic or an order");
  if (!column_defaults_.contains(column) && column_defaults_.size() >= EditorPolicy::max_column_defaults) throw pluss::Error("Column default limit reached");
  column_defaults_[column] = ColumnDefault{std::move(aggregate), std::move(order)};
}

// The shape of a number card on a canvas page, as width over height: the section, the card in it and the pocket in the card are each a share of the one before,
// and the stage itself has the shape the report setting canvasShape names. Empty for a card that is not on a canvas.
template <class Page, class Card>   // the page and card types are private to Project, so the caller names them
std::optional<double> canvas_aspect_of(const Page& page, const Card& visual, double stage) {
  if (!page.canvas || visual.plot != "kpi") return std::nullopt;
  const auto* section = page.panel_named(visual.panel);
  if (!section || section->box.h <= 0 || visual.box.h <= 0 || visual.pockets.main.h <= 0) return std::nullopt;
  const double wide = static_cast<double>(section->box.w) * visual.box.w * visual.pockets.main.w;
  const double tall = static_cast<double>(section->box.h) * visual.box.h * visual.pockets.main.h;
  return wide / tall * stage;
}

std::map<std::string, std::string> Project::plot_settings(const ReportPage& page, const Visual& visual, bool resolved) const {
  auto settings = charts::effective(defaults_, page.defaults, visual.settings);
  // A setting that holds a number may name a parameter instead (@name); the shared file keeps the name so a reader can move it.
  if (resolved)
    for (const char* key : {"scale", "kpiScale", "kpiTarget", "gaugeMin", "gaugeMax"})
      if (const auto at = settings.find(key); at != settings.end()) at->second = resolve(at->second);
  // A choice (such as the comparison of a card) may name a parameter too; the parameter's value is the choice.
  if (resolved)
    for (auto& [key, value] : settings)
      if (value.size() > 1 && value.front() == '@' && parameters_.contains(value.substr(1))) value = parameters_.at(value.substr(1));
  if (const auto aspect = canvas_aspect_of(page, visual, canvas_ratio())) settings["kpiAspect"] = std::to_string(*aspect);
  if (const auto found = column_defaults_.find(visual.measure); found != column_defaults_.end() && !found->second.aggregate.empty() && !settings.contains("aggregate"))
    settings["aggregate"] = found->second.aggregate;
  if (const auto found = column_defaults_.find(visual.group); found != column_defaults_.end() && !found->second.order.empty() && !settings.contains("order"))
    settings["order"] = found->second.order;
  // The value axis reads as the measure does: a scaled number as K, M or B, a percent as a percent, unless the plot chose a reading itself.
  if (!settings.contains("numbers") && !visual.measure.empty() && tables_.contains(page.table)) {
    const auto& workspace = tables_.at(page.table);
    const auto& format = page.table == table_name_ ? effective_format(table_format_, column_formats_, visual.measure)
                                                    : effective_format(workspace.table_format, workspace.column_formats, visual.measure);
    if (format.style == "percent") settings["numbers"] = "percent";
    else if (format.scale != "none") settings["numbers"] = "compact";
  }
  return settings;
}

void Project::filter_page(std::size_t index, std::string feature, std::string relation, std::string value) {
  if (index != active_page_) throw pluss::Error("Select the page first");
  auto& page = pages_.at(index);
  if (page.locked) throw pluss::Error("Unlock the page first");
  if (page.table.empty()) throw pluss::Error("Add a visual to this page first");
  if (feature.empty() && relation.empty() && value.empty()) { page.filter.reset(); return; }
  if (feature.empty() || value.empty()) throw pluss::Error("Choose a column and value");
  ProjectStep step{0, StepKind::Filter, std::move(feature), std::move(relation), std::move(value)};
  auto checked = step;
  checked.value = resolve(checked.value);
  (void)replay(page_tables(page, {step.feature}), page.table, std::span(&checked, 1), linker());
  page.filter = std::move(step);
}

void Project::page_command(std::string_view action, std::size_t index, std::string name,
                           std::string group, std::string measure, std::string colour, std::string plot, std::size_t cell, std::string z) {
  if (index >= pages_.size()) throw pluss::Error("Unknown report page");
  auto& page = pages_[index];
  if (action == "unhide") page.hidden = false;
  if (page.hidden) throw pluss::Error("Unhide the page first");
  if (action == "select" || action == "unhide") { active_page_ = index; return; }
  if (action == "lock" || action == "unlock") { page.locked = action == "lock"; return; }
  if (page.locked && (action == "remove" || action == "rename" || action == "colour" ||
      action == "bind" || action == "insert"))
    throw pluss::Error("Unlock the page first");
  if (action == "tabColour") {
    if (!colour.empty()) (void)parse_colour(colour);
    page.tab_colour = std::move(colour);
    return;
  }
  if (action == "remove" || action == "hide") {
    if (active_page_ == index) {
      auto next = index + 1;
      while (next < pages_.size() && pages_[next].hidden) ++next;
      if (next == pages_.size()) {
        next = index;
        while (next && pages_[next - 1].hidden) --next;
        if (!next) throw pluss::Error("Keep at least one visible page");
        --next;
      }
      active_page_ = next;
    }
    if (action == "hide") page.hidden = true;
    else {
      const auto gone = pages_[index].name;
      pages_.erase(pages_.begin() + index);
      for (auto& other : pages_)   // a button to a page that is gone goes with it
        other.links.erase(std::remove_if(other.links.begin(), other.links.end(), [&](const auto& link) { return link.target == gone; }), other.links.end());
      if (active_page_ > index) --active_page_;
    }
    return;
  }
  if (index != active_page_ && (action == "colour" || action == "bind" || action == "insert"))
    throw pluss::Error("Select the page first");
  if (action == "colour") {
    if (colour.empty()) colour = EditorPolicy::default_plot_colour;
    (void)parse_colour(colour);
    if (page.visuals.empty()) throw pluss::Error("Select a plot first");
    page.visuals.at(page.selected).colour = std::move(colour);
    return;
  }
  if (action == "bind" || action == "insert") {
    page.pick.reset();
    page.drill.reset();
    if (!has_source()) throw pluss::Error("Load a table first");
    const bool adding = action == "insert" || page.visuals.empty();
    if (adding && page.visuals.size() >= EditorPolicy::max_visuals) throw pluss::Error("Page plot limit reached");
    const auto& source = page.table.empty() ? table_name_ : page.table;
    Visual next = adding ? Visual{} : page.visuals.at(page.selected);
    if (!plot.empty()) next.plot = std::move(plot);
    const auto& kind = plot_kind(next.plot);
    if (kind.family.single) group = measure; // one column serves as both
    ReportPage probe = page;   // a page with no plot yet takes the table that is open
    probe.table = source;
    std::vector<std::string> as_category;
    if (!kind.family.bindless && !kind.family.single && !kind.family.numeric_x) { as_category.push_back(group); if (kind.is_grid()) as_category.push_back(z); }
    {
      // A card may read a column of a table that links to this one: it is checked against that table, not joined on.
      Visual asked;
      asked.plot = next.plot;
      asked.measure = measure;
      if (reads_apart(probe, asked)) {
        const auto owner = measure.substr(0, measure.find('.'));
        const auto names = evaluate_table(owner).features();   // the columns after the table's steps
        // Every column the plot names is a column of that table, written with or without its name in front.
        for (const std::string* column : {&measure, &group, &z}) {
          if (column->empty()) continue;
          const auto bare = column->rfind(owner + ".", 0) == 0 ? column->substr(owner.size() + 1) : *column;
          if (std::find(names.begin(), names.end(), bare) == names.end()) throw pluss::Error(owner + " has no column " + bare);
        }
      } else {
        validate_binding(page_tables(probe, {group, measure, z}, as_category).frame(source), group, measure, z, kind);
      }
    }
    if (!adding && next.plot != page.visuals[page.selected].plot)
      charts::retain_supported(next.settings, kind.capabilities);
    next.group = std::move(group);
    next.measure = std::move(measure);
    next.z = std::move(z);
    if (adding && page.canvas) {
      // On a canvas page a plot is a card in a section: it takes the first free box there.
      if (!page.panel_named(name)) throw pluss::Error("Choose a section for the card");
      const auto room = page.room_in(name);
      if (!room) throw pluss::Error("There is no room in " + name + " for another card");
      next.panel = name;
      next.box = *room;
      // A card on a canvas page holds its plot alone: no Total, Average and Rows tiles (a pocket can carry any such line), and its title and content start at the left.
      if (plot_kind(next.plot).capabilities.supports(charts::Requirement::Still)) {
        next.settings.emplace("showCards", "false");
        next.settings.emplace("titleAlign", "left");
        next.settings.emplace("cardAlign", "left");
      }
      page.selected = page.visuals.size();
      page.visuals.push_back(std::move(next));
      page.table = source;
    } else if (adding && action == "insert" && !name.empty()) {
      // Into a cell of a card: after the plots the card already holds, in the cell asked for.
      const auto* grid = page.card_grid(name);
      if (!grid) throw pluss::Error("Unknown card");
      if (!cell || cell > grid->columns * grid->rows) throw pluss::Error("Unavailable card cell");
      next.card = name;
      next.slot = cell;
      if (!page.card_has_room(*grid, next)) throw pluss::Error("That card cell already holds a plot");
      page.settle_cards();
      const auto root = page.top(name);   // the plots of a card and of the cards inside it stay together, after the ones already there
      const auto* base = page.card_grid(root);
      next.cell = base->cell;
      const auto members = std::count_if(page.visuals.begin(), page.visuals.end(), [&](const Visual& v) { return !v.card.empty() && page.top(v.card) == root; });
      const auto position = base->at + static_cast<std::size_t>(members);
      page.visuals.insert(page.visuals.begin() + static_cast<std::ptrdiff_t>(position), std::move(next));
      for (auto& other : page.cards) if (other.name != root && other.parent.empty() && other.at >= position) ++other.at;
      page.settle_cards();
      page.selected = position;
      page.table = source;
    } else if (adding) {
      next.cell = page.free_cell(cell);
      if (!page.visuals.empty()) {
        next.width = kind.card ? EditorPolicy::card_columns : EditorPolicy::canvas_columns / 2;
        if (page.visuals.size() == 1 && page.visuals.front().width == EditorPolicy::canvas_columns &&
            !page.visuals.front().height) page.visuals.front().width = next.width;
      }
      page.selected = page.visuals.size();
      page.visuals.push_back(std::move(next));
      if (page.columns) page.order_cells(page.visuals.back().cell);
      page.settle_cards();
      page.table = source;
    } else page.visuals[page.selected] = std::move(next);
    return;
  }
  const auto taken = [&](const std::string& candidate) {
    return std::any_of(pages_.begin(), pages_.end(), [&](const auto& entry) { return entry.name == candidate; });
  };
  if (action == "rename") {
    validate_page_name(name);
    if (name != page.name && taken(name)) throw pluss::Error("Page name already in use");
    for (auto& other : pages_)   // buttons that open this page follow its name
      for (auto& link : other.links) if (link.target == page.name) link.target = name;
    page.name = std::move(name);
    return;
  }
  if (action != "add" && action != "addCanvas" && action != "duplicate" && action != "insertPage") throw pluss::Error("Unknown page command");
  if (pages_.size() >= EditorPolicy::max_pages) throw pluss::Error("Report page limit reached");
  auto next = action == "duplicate" ? page : ReportPage{};
  auto number = pages_.size() + 1;
  do { next.name = "Page " + std::to_string(number++); } while (taken(next.name));
  next.locked = false;
  if (action == "addCanvas") next.canvas = true;
  const auto position = action == "insertPage" ? index : pages_.size();
  pages_.insert(pages_.begin() + position, std::move(next));
  active_page_ = position;
}

void Project::ask(std::size_t index, std::string question, const std::string& section) {
  if (index >= pages_.size()) throw pluss::Error("Unknown report page");
  if (!has_source()) throw pluss::Error("Load a table first");
  const auto& page = pages_[index];
  const auto source = page.table.empty() ? table_name_ : page.table;
  const auto frame = page_tables(page, {}).frame(source);
  std::vector<ask::Column> columns;
  for (const auto& name : frame.features()) {
    using Kind = pluss::table::ShelfKind;
    const auto kind = frame.features(name).kind();
    columns.push_back({name, kind == Kind::Series ? ask::Kind::Number : kind == Kind::Timeline ? ask::Kind::Date : ask::Kind::Text});
  }
  const auto plan = ask::parse(question, columns);
  page_command("insert", index, section, plan.group, plan.measure, {}, plan.plot);   // a canvas page puts the answer in the section asked for
  std::string settings = "{\"title\":" + json_string(plan.title) + ",\"aggregate\":" + json_string(plan.statistic);
  if (!section.empty()) settings += ",\"showCards\":\"false\",\"titleAlign\":\"left\",\"cardAlign\":\"left\"";   // a canvas card keeps the defaults it was inserted with
  if (!plan.order.empty()) settings += ",\"order\":" + json_string(plan.order);
  if (plan.limit) settings += ",\"limit\":" + json_string(std::to_string(plan.limit));
  settings += "}";
  format_chart(index, settings, {}, {});
}

std::string Project::state_json() const {
  std::string modes = "[";
  for (const auto& entry : join_modes) {
    if (modes.size() > 1) modes += ',';
    modes += json_string(entry.first);
  }
  modes += ']';
  std::string tables = "[";
  for (const auto& [name, workspace] : tables_) {
    if (tables.size() > 1) tables += ',';
    const auto& frame = nexus_.frame(name);
    const auto title = titles_.find(name);
    tables += "{\"name\":" + json_string(name) +
              ",\"rows\":" + std::to_string(frame.ncases()) +
              ",\"title\":" + json_string(title == titles_.end() ? std::string() : title->second) +
              ",\"columns\":[";
    for (const auto& feature : frame.features()) {
      if (tables.back() != '[') tables += ',';
      tables += json_string(feature);
    }
    tables += "]}";
  }
  tables += ']';
  const auto preview = has_source() ? std::optional{evaluate(preview_id_)} : std::nullopt;
  const auto final = has_source() ? std::optional{evaluate()} : std::nullopt;
  const auto rows = final ? final->ncases() : 0;
  std::string measures = "[";
  if (has_source()) {
    const auto& values = view().measures;
    for (const auto& step : steps_) {
      if (step.kind != StepKind::FormulaMeasure) continue;
      if (measures.size() > 1) measures += ',';
      measures += "{\"name\":" + json_string(step.feature) + ",\"value\":" +
                  json_string(std::to_string(values.at(step.id))) + '}';
    }
  }
  measures += ']';
  std::string steps = "[";
  for (const auto& step : steps_) {
    if (steps.size() > 1) steps += ',';
    steps += step_json(step);
  }
  steps += ']';
  static const auto schema = chart_sections_json();
  static const auto style_schema = style_sections_json();
  std::string series_swatches = "{";
  for (const auto& [name, colour] : EditorPolicy::series_swatches)
    series_swatches += (series_swatches.size() > 1 ? "," : "") + json_string(name) + ":" + json_string(colour);
  series_swatches += '}';
  return "{\"chartSections\":" + schema + ",\"styleSections\":" + style_schema + ",\"defaultColour\":" + json_string(EditorPolicy::default_plot_colour) +
         ",\"seriesSwatches\":" + series_swatches +
         ",\"relations\":" + relations_brief_json() + ",\"workspace\":" + json_string(workspace_) + ",\"file\":" + json_string(file_.string()) + ",\"table\":" + json_string(table_name_) +
         ",\"previewCount\":" + std::to_string(preview ? preview->ncases() : 0) +
         ",\"previewFeatures\":" + std::to_string(preview ? preview->nfeatures() : 0) +
         ",\"separators\":{\"list\":" + json_string(std::string(1, EditorPolicy::list_separator)) +
         ",\"pair\":" + json_string(std::string(1, EditorPolicy::pair_separator)) + "}" +
         ",\"limits\":{\"maxImportBytes\":" + std::to_string(EditorPolicy::import_ceiling()) +
         ",\"memoryBytes\":" + std::to_string(EditorPolicy::physical_memory()) +
         ",\"maxFormatDecimals\":" + std::to_string(max_format_decimals) +
         ",\"maxSteps\":" + std::to_string(EditorPolicy::max_steps) +
         ",\"maxTables\":" + std::to_string(EditorPolicy::max_tables) +
         ",\"exportRows\":" + std::to_string(EditorPolicy::export_rows) +
         ",\"previewRows\":" + std::to_string(EditorPolicy::preview_rows) +
         ",\"previewColumns\":" + std::to_string(EditorPolicy::preview_columns) +
         ",\"maxWindowRows\":" + std::to_string(EditorPolicy::max_window_rows) +
         ",\"gridOverscanRows\":" + std::to_string(EditorPolicy::grid_overscan_rows) +
         ",\"gridVisibleRows\":" + std::to_string(EditorPolicy::grid_visible_rows) +
         ",\"maxSelectionCells\":" + std::to_string(EditorPolicy::max_selection_cells) + "}" +
         ",\"joinModes\":" + modes + ",\"tables\":" + tables + "," + column_metadata(final ? &*final : nullptr) + "," + linked_columns_json(table_name_) +
         ",\"operations\":" + operations_json(rows) +
         ",\"numberFormat\":" + format_json(table_format_) +
         ",\"columnFormats\":" + column_formats_json(column_formats_) +
         ",\"measures\":" + measures + ",\"steps\":" + steps +
         ",\"previewStep\":" + json_string(preview_id_ ? std::to_string(preview_id_) : "") +
         ",\"canUndo\":" + (undo_.empty() && report_undo_.empty() ? "false" : "true") +
         ",\"canRedo\":" + (redo_.empty() && report_redo_.empty() ? "false" : "true") +
         ",\"preview\":" + json_string(preview_html()) + '}';
}

std::string Project::canvas_json(std::size_t page) const {
  if (page >= pages_.size()) throw pluss::Error("Unknown report page");
  const auto& entry = pages_[page];
  std::string panels, boxes;
  for (const auto& panel : entry.panels)
    panels += std::string(panels.empty() ? "" : ",") + "{\"name\":" + json_string(panel.name) + ",\"x\":" + std::to_string(panel.box.x) + ",\"y\":" + std::to_string(panel.box.y) +
              ",\"w\":" + std::to_string(panel.box.w) + ",\"h\":" + std::to_string(panel.box.h) + ",\"style\":" + settings_json(panel.style) + "}";
  for (const auto& visual : entry.visuals)
    boxes += std::string(boxes.empty() ? "" : ",") + "{\"panel\":" + json_string(visual.panel) + ",\"bx\":\"" + std::to_string(visual.box.x) + "\",\"by\":\"" + std::to_string(visual.box.y) +
             "\",\"bw\":\"" + std::to_string(visual.box.w) + "\",\"bh\":\"" + std::to_string(visual.box.h) + "\"" + pockets_json(visual.style, visual.pockets) + "}";
  return "{\"canvasOnly\":true,\"index\":" + std::to_string(page) + ",\"stageAspect\":" + std::to_string(canvas_ratio()) + ",\"panels\":[" + panels + "],\"boxes\":[" + boxes + "]" +
         ",\"canUndo\":" + (undo_.empty() && report_undo_.empty() ? "false" : "true") + ",\"canRedo\":" + (redo_.empty() && report_redo_.empty() ? "false" : "true") + "}";
}

std::string Project::quality_json(bool brief) const {
  if (!has_source()) throw pluss::Error("Import a CSV before inspecting data quality");
  const auto frame = evaluate(preview_id_);
  const auto duplicates = brief ? std::int64_t{0} : frame.duplicated().sum().to_int();   // counted from the flags: no copy of the table is made
  std::string result = "{\"rows\":" + std::to_string(frame.ncases()) +
                       ",\"duplicateRows\":" + std::to_string(duplicates) +
                       ",\"columns\":[";
  for (const auto& name : frame.features()) {
    const auto values = frame.features(name);
    if (result.back() != '[') result += ',';
    result += "{\"name\":" + json_string(name) + ",\"kind\":" + json_string(values.ptype()) +
              ",\"null\":" + std::to_string(values.nnull()) +
              ",\"nan\":" + std::to_string(values.nnan()) +
              ",\"positiveInf\":" + std::to_string(brief ? 0 : values.nposinf()) +
              ",\"negativeInf\":" + std::to_string(brief ? 0 : values.nneginf()) + ",\"suggestions\":[";
    // A suggestion is a registry operation with its arguments filled in, so applying it is an ordinary step.
    bool first = true;
    const auto suggest = [&](const char* label, const char* operation, const std::vector<std::string>& args) {
      if (!first) result += ',';
      first = false;
      result += "{\"label\":" + json_string(label) + ",\"operation\":" + json_string(operation) + ",\"args\":[";
      for (std::size_t i = 0; i < args.size(); ++i) result += (i ? "," : "") + json_string(args[i]);
      result += "]}";
    };
    if (!brief && values.kind() == pluss::table::ShelfKind::Note && values.nnull() < frame.ncases()) {
      const auto fits = [&](auto convert) {
        try { return convert().nnull() <= values.nnull(); } catch (const pluss::Error&) { return false; }
      };
      if (fits([&] { return values.cast().series(); }))
        suggest("Looks like numbers: convert", "to_number", {name, name + EditorPolicy::converted_suffix});
      else if (fits([&] { return values.cast().timeline(); }))
        suggest("Looks like dates: convert", "to_date", {name, name + EditorPolicy::converted_suffix});
    }
    result += "]}";
  }
  result += "],\"suggestions\":[";
  if (duplicates > 0)
    result += "{\"label\":\"Remove duplicate rows\",\"operation\":\"duplicates\",\"args\":[]}";
  return result + "]}";
}

fs::path Project::recovery_path(fs::path file) { return file += ".recovery"; }

void Project::set_workspace(std::string data) {
  if (data.empty()) return;
  if (data.size() > EditorPolicy::max_workspace_bytes) throw pluss::Error("Workspace settings too large");
  auto value = JsonReader(data).parse();
  if (!value || value->kind != Json::Kind::Object) throw pluss::Error("Invalid workspace settings");
  workspace_ = std::move(data);
}

void Project::set_defaults(std::string_view settings) {
  const auto json = JsonReader(settings).parse();
  if (!json) throw pluss::Error("Invalid project defaults");
  defaults_ = charts::validate_defaults(*json);
}

std::string Project::defaults_json() const {
  return pluss::bi::detail::json_object({defaults_.begin(), defaults_.end()});
}

std::vector<fs::path> Project::migrate_stored() {
  std::vector<fs::path> obsolete;
  if (portable_) return obsolete;
  stash_active();
  const auto dir = assets();
  for (auto& [name, workspace] : tables_) {
    auto& source = workspace.source;
    if (source.extension() != ".csv" || source.stem() != name || fs::weakly_canonical(source.parent_path()) != fs::weakly_canonical(dir)) continue;   // only the copies this project made
    storage::Scratch staging(dir);
    const auto target = dir / (name + EditorPolicy::stored_extension);
    fs::rename(write_stored(nexus_.frame(name), staging.root, name), target);
    obsolete.push_back(source);
    source = target;
    if (name == table_name_) source_ = target;
  }
  return obsolete;
}

void Project::save() {
  const auto obsolete = migrate_stored();
  persist(file_, portable_);
  fs::remove(recovery_path(file_));
  edited_ = false;
  for (const auto& old : obsolete) { std::error_code ignored; fs::remove(old, ignored); }
}

void Project::checkpoint() const {
  if (edited_) persist(recovery_path(file_), portable_);
}

fs::path Project::convert() const {
  auto target = file_;
  target.replace_extension(portable_ ? ".pbw" : ".pbi");
  auto base = target.stem().string();
  for (unsigned i = 2; fs::exists(target) || fs::exists(target.string() + ".assets") ||
       fs::exists(recovery_path(target)); ++i)
    target = file_.parent_path() / (base + "-" + std::to_string(i) + target.extension().string());
  persist(target, !portable_, portable_);
  return target;
}

void Project::save_as(fs::path destination) {
  destination = fs::absolute(std::move(destination)).lexically_normal();
  const auto extension = destination.extension();
  if (extension != ".pbw" && extension != ".pbi") throw pluss::Error("Choose a .pbw or .pbi project");
  if (fs::exists(destination) || fs::exists(destination.string() + ".assets"))
    throw pluss::Error(destination.filename().string() + " already exists");
  if (fs::is_symlink(destination.parent_path())) throw pluss::Error("Linked project folder");
  const bool portable = extension == ".pbi";
  if (!portable && !portable_) {
    // The data a project manages sits beside its file, so it travels with the copy; other sources stay where they are.
    const auto from = fs::path(file_.string() + ".assets");
    const auto to = fs::path(destination.string() + ".assets");
    if (fs::exists(from)) {
      fs::create_directories(to.parent_path());
      fs::copy(from, to, fs::copy_options::recursive);
    }
    const auto moved = [&](fs::path& source) {
      const auto inside = source.lexically_relative(from);   // a path compared as a path, whatever separator the system writes
      if (!inside.empty() && inside != "." && *inside.begin() != "..") source = to / inside;
    };
    moved(source_);
    for (auto& [name, workspace] : tables_) moved(workspace.source);
  }
  persist(destination, portable);
  fs::remove(recovery_path(file_));
  edited_ = false;
  file_ = destination;
  portable_ = portable;
}

void Project::persist(const fs::path& destination, bool portable, bool unpack) const {
  fs::create_directories(destination.parent_path());
  storage::Scratch staging(destination.parent_path());
  auto pending = staging.root / "project";
  std::vector<fs::path> extracts;
  const auto history = [](const auto& stack) {
    std::string json = "[";
    for (const auto& state : stack) {
      if (json.size() > 1) json += ',';
      json += steps_json(state);
    }
    return json + ']';
  };
  std::string json = "{\n  \"version\": " + std::to_string(EditorPolicy::project_version) +
                     ",\n  \"canvas\": " + std::to_string(EditorPolicy::canvas_columns) +
                     ",\n  \"activeTable\": " + json_string(table_name_) +
                     ",\n  \"workspace\": " + json_string(workspace_) +
                     ",\n  \"defaults\": " + defaults_json() +
                     ",\n  \"report\": " + pages_json() +
                     ",\n  \"tables\": [";
  for (const auto& [name, workspace] : tables_) {
    if (json.back() != '[') json += ',';
    const auto& source = name == table_name_ ? source_ : workspace.source;
    const auto& steps = name == table_name_ ? steps_ : workspace.steps;
    const auto& number_format = name == table_name_ ? table_format_ : workspace.table_format;
    const auto& column_formats = name == table_name_ ? column_formats_ : workspace.column_formats;
    std::string reference;
    if (!portable && !unpack) reference = fs::relative(source, file_.parent_path()).generic_string();
    if (portable || unpack) {
      const auto& frame = nexus_.frame(name);
      storage::check_shape(frame.ncases(), frame.nfeatures());
      auto output = staging.root / (name + ".parquet");
      frame.save_parquet(output.string());
      if (portable) {
        reference = storage::extract_name(extracts.size());
        extracts.push_back(output);
      } else {
        storage::check_parquet(output);
        auto dir = fs::path(destination.filename().string() + ".assets") / EditorPolicy::asset_directory;
        fs::create_directories(staging.root / dir);
        reference = (dir / output.filename()).generic_string();
        fs::rename(output, staging.root / reference);
      }
    }
    const bool active = name == table_name_;
    json += "\n    {\"name\":" + json_string(name) +
            ",\"source\":" + json_string(reference) +
            ",\"schema\":" + schema_json(nexus_.frame(name)) +
            ",\"steps\":" + steps_json(steps) +
            ",\"preview\":" + json_string(std::to_string(active ? preview_id_ : workspace.preview_id)) +
            ",\"undo\":" + history(active ? undo_ : workspace.undo) +
            ",\"redo\":" + history(active ? redo_ : workspace.redo) +
            ",\"numberFormat\":" + format_json(number_format) +
            ",\"columnFormats\":" + column_formats_json(column_formats) + '}';
  }
  json += "\n  ],\n  \"relations\": " + relations_brief_json();
  json += ",\n  \"titles\": {";
  for (const auto& [name, title] : titles_) {
    if (json.back() != '{') json += ',';
    json += json_string(name) + ':' + json_string(title);
  }
  json += "},\n  \"origins\": {";
  for (const auto& [name, origin] : origins_) {
    if (json.back() != '{') json += ',';
    const auto& o = origin.options;
    json += json_string(name) + ":{\"location\":" + json_string(origin.location) +
            ",\"rows\":" + (o.rows ? std::to_string(*o.rows) : std::string("0")) +
            ",\"delimiter\":" + json_string(o.delimiter ? std::string(1, o.delimiter) : std::string()) +
            ",\"decimal\":" + json_string(std::string(1, o.decimal)) +
            ",\"thousands\":" + json_string(o.thousands ? std::string(1, o.thousands) : std::string()) +
            ",\"comment\":" + json_string(o.comment ? std::string(1, o.comment) : std::string()) +
            ",\"missing\":[";
    for (std::size_t i = 0; i < o.missing.size(); ++i) json += (i ? "," : "") + json_string(o.missing[i]);
    json += std::string("],\"dayFirst\":") + (o.day_first ? "true" : "false") + ",\"header\":" + (o.header ? "true" : "false") +
            ",\"detect\":" + (o.detect ? "true" : "false") + ",\"usualMissing\":" + (o.usual_missing ? "true" : "false") + '}';
  }
  json += "}\n}\n";
  if (json.size() > EditorPolicy::max_project_bytes) throw pluss::Error("Project manifest exceeds size limit");
  if (portable) storage::pack(pending, json, extracts);
  else storage::write(pending, json);
  if (unpack && !tables_.empty()) {
    auto dir = fs::path(destination.string() + ".assets");
    fs::rename(staging.root / dir.filename(), dir);
  }
  fs::rename(pending, destination);
}

void Project::read_report(const Json& root, bool legacy_page, std::size_t file_canvas) {
  const auto& report = required(root, "report", Json::Kind::Object);
  const auto& pages = required(report, "pages", Json::Kind::Array).array;
  parameters_.clear();
  if (const auto* named = report.get("parameters")) {
    if (named->kind != Json::Kind::Object || named->object.size() > EditorPolicy::max_parameters) throw pluss::Error("Invalid parameters");
    for (const auto& [name, value] : named->object) parameters_[name] = value.text();
  }
  parameter_specs_.clear();
  if (const auto* specs = report.get("parameterSpecs")) {
    if (specs->kind != Json::Kind::Object) throw pluss::Error("Invalid parameters");
    for (const auto& [name, entry] : specs->object) {
      ParameterSpec spec{required_text(entry, "kind")};
      if (const auto* options = entry.get("options")) for (const auto& option : options->array) spec.options.push_back(option.text());
      if (entry.get("low")) spec.low = std::stod(required_text(entry, "low"));
      if (entry.get("high")) spec.high = std::stod(required_text(entry, "high"));
      if (entry.get("step")) spec.step = std::stod(required_text(entry, "step"));
      parameter_specs_[name] = std::move(spec);
    }
  }
  report_settings_.clear();
  themes_.clear();
  column_defaults_.clear();
  if (const auto* saved = report.get("settings")) {
    if (saved->kind != Json::Kind::Object) throw pluss::Error("Invalid report settings");
    for (const auto& [key, value] : saved->object) report_setting(key, value.text());
  }
  if (const auto* saved = report.get("themes")) {
    if (saved->kind != Json::Kind::Object || saved->object.size() > EditorPolicy::max_themes) throw pluss::Error("Invalid themes");
    for (const auto& [name, value] : saved->object) {
      const auto valid = charts::validate_defaults(value);
      themes_[name] = pluss::bi::detail::json_object({valid.begin(), valid.end()});
    }
  }
  if (const auto* saved = report.get("columnDefaults")) {
    if (saved->kind != Json::Kind::Object || saved->object.size() > EditorPolicy::max_column_defaults) throw pluss::Error("Invalid column defaults");
    for (const auto& [name, value] : saved->object) {
      const auto* aggregate = value.get("aggregate");
      const auto* order = value.get("order");
      column_default("set", name, aggregate ? aggregate->text() : "", order ? order->text() : "");
    }
  }
  if (pages.empty() || pages.size() > EditorPolicy::max_pages) throw pluss::Error("Invalid page count");
  pages_.clear();
  for (const auto& entry : pages) {
    ReportPage page{required_text(entry, "name"), required_text(entry, "table")};
    const auto number = [](const Json& item, const char* key) {
      const auto text = required_text(item, key);
      std::size_t n{};
      const auto [end, ec] = std::from_chars(text.data(), text.data()+text.size(), n);
      if (ec != std::errc{} || end != text.data()+text.size()) throw pluss::Error("Invalid plot layout");
      return n;
    };
    const auto read_visual = [&](const Json& item) {
      Visual visual{required_text(item, "group"), required_text(item, "measure")};
      if (item.get("plot")) visual.plot = required_text(item, "plot");
      if (item.get("colour")) visual.colour = required_text(item, "colour");
      const auto& kind = plot_kind(visual.plot);
      if (item.get("z")) visual.z = required_text(item, "z");
      if (item.get("tooltip")) visual.tooltip = required_text(item, "tooltip");
      if (item.get("card")) visual.card = required_text(item, "card");
      if (item.get("panel")) {
        visual.panel = required_text(item, "panel");
        visual.box = {static_cast<long>(number(item, "bx")), static_cast<long>(number(item, "by")), static_cast<long>(number(item, "bw")), static_cast<long>(number(item, "bh"))};
        const auto read_box = [&](const Json& node) {
          return canvas::Rect{static_cast<long>(number(node, "x")), static_cast<long>(number(node, "y")), static_cast<long>(number(node, "w")), static_cast<long>(number(node, "h"))};
        };
        const auto read_style = [&](const Json* node) { return node ? style::validate(*node) : style::Settings{}; };
        visual.style = read_style(item.get("cardStyle"));
        if (const auto* main = item.get("main")) visual.pockets.main = read_box(*main);
        visual.pockets.main_style = read_style(item.get("mainStyle"));
        if (const auto* list = item.get("pockets")) {
          if (list->kind != Json::Kind::Array || list->array.size() > EditorPolicy::max_pockets) throw pluss::Error("Invalid pockets");
          for (const auto& entry : list->array)
            visual.pockets.items.push_back({required_text(entry, "id"), entry.get("kind") ? required_text(entry, "kind") : std::string("text"),
                                            entry.get("text") ? required_text(entry, "text") : std::string(), read_box(*entry.get("box")), read_style(entry.get("style"))});
          for (const auto& box : visual.pockets.boxes()) if (!canvas::inside(box, {0, 0, canvas::whole, canvas::whole})) throw pluss::Error("Invalid pocket");
        }
      }
      if (item.get("slot")) visual.slot = number(item, "slot");
      if (item.get("across")) visual.across = number(item, "across");
      if (item.get("down")) visual.down = number(item, "down");
      if (item.get("mergeAcross")) visual.merge_across = number(item, "mergeAcross");
      if (item.get("mergeDown")) visual.merge_down = number(item, "mergeDown");
      if (const auto* bound = item.get("bind")) {
        if (bound->kind != Json::Kind::Object || bound->object.size() > 3) throw pluss::Error("Invalid parameter binding");
        for (const auto& [field, name] : bound->object) visual.bind[field] = name.text();
      }
      if (const auto* levels = item.get("levels")) {
        if (levels->kind != Json::Kind::Array || levels->array.size() < 2 || levels->array.size() > EditorPolicy::max_drill_levels)
          throw pluss::Error("Invalid drill levels");
        for (const auto& level : levels->array) visual.levels.push_back(level.text());
      }
      kind.check_depth(visual.z);
      (void)parse_colour(visual.colour);
      if (const auto* settings = item.get("settings")) visual.settings = charts::validate(*settings, kind.capabilities, nullptr, true);
      if (!legacy_page) {
        visual.resize(number(item, "width") * EditorPolicy::canvas_columns / file_canvas, number(item, "height"));
        visual.cell = item.get("cell") ? number(item, "cell") : 0;
        if (visual.cell > page.columns * page.rows || (page.columns &&
            (!visual.cell || (!page.visuals.empty() && (visual.cell < page.visuals.back().cell ||
              (visual.cell == page.visuals.back().cell && (visual.card.empty() || page.visuals.back().card.empty())))))))   // plots of one outer card, nested or not, share its cell
          throw pluss::Error("Invalid plot cell");
      }
      if (legacy_page && page.table.empty() && visual.group.empty() && visual.measure.empty()) return;
      if (!kind.family.bindless && (visual.group.empty() || visual.measure.empty())) throw pluss::Error("Incomplete plot binding");
      page.visuals.push_back(std::move(visual));
    };
    if (legacy_page) read_visual(entry);
    else {
      if (entry.get("columns") || entry.get("rows")) {
        page.columns = number(entry, "columns");
        page.rows = number(entry, "rows");
        page.validate_layout(page.columns, page.rows);
        if (entry.get("weightColumns")) page.column_weights = required_text(entry, "weightColumns");
        if (entry.get("rowHeights")) page.row_heights = required_text(entry, "rowHeights");
      }
      const auto& visuals = required(entry, "visuals", Json::Kind::Array).array;
      if (visuals.size() > EditorPolicy::max_visuals) throw pluss::Error("Too many plots");
      for (const auto& item : visuals) read_visual(item);
      if (const auto* cards = entry.get("cards")) {
        if (cards->kind != Json::Kind::Array) throw pluss::Error("Invalid cards");
        for (const auto& item : cards->array) {
          ReportPage::CardGrid grid{required_text(item, "name"), number(item, "columns"), number(item, "rows"), number(item, "at"),
                                    item.get("cell") ? number(item, "cell") : 0, item.get("heights") ? required_text(item, "heights") : std::string{}};
          if (item.get("weights")) grid.weights = required_text(item, "weights");
          if (item.get("space")) grid.space = required_text(item, "space");
          if (item.get("parent")) { grid.parent = required_text(item, "parent"); grid.slot = number(item, "slot"); }
          if (item.get("direction")) {
            grid.direction = required_text(item, "direction");
            if (grid.direction != "horizontal" && grid.direction != "vertical") throw pluss::Error("Invalid container");
          }
          if (item.get("mergeAcross")) grid.merge_across = number(item, "mergeAcross");
          if (item.get("mergeDown")) grid.merge_down = number(item, "mergeDown");
          if (!grid.columns || !grid.rows || grid.columns > EditorPolicy::max_card_cells / grid.rows || page.card_grid(grid.name))
            throw pluss::Error("Invalid card");
          page.cards.push_back(std::move(grid));
        }
      }
      // A file from before cards had a grid names a card on each of its plots: that card becomes one row of cells.
      for (std::size_t at = 0; at < page.visuals.size(); ++at) {
        const auto name = page.visuals[at].card;
        if (name.empty() || page.card_grid(name)) continue;
        std::size_t members = 0;
        for (std::size_t i = at; i < page.visuals.size() && page.visuals[i].card == name; ++i) page.visuals[i].slot = ++members;
        if (members > EditorPolicy::max_card_cells) throw pluss::Error("Invalid card");
        page.cards.push_back({name, members, 1, at});
      }
      for (const auto& grid : page.cards) {   // a card inside another hangs from a card that exists, within the depth allowed, in a free cell
        if (grid.parent.empty()) continue;
        const auto* up = page.card_grid(grid.parent);
        if (!up || up == &grid || page.card_depth(grid.name) > EditorPolicy::max_card_depth || !page.card_slot_free(*up, grid.slot, &grid)) throw pluss::Error("Invalid card");
      }
      for (const auto& v : page.visuals) {
        if (v.card.empty()) continue;
        const auto* grid = page.card_grid(v.card);
        if (!grid || !v.slot || v.slot > grid->columns * grid->rows) throw pluss::Error("Invalid card cell");
        if (!page.card_has_room(*grid, v, &v)) throw pluss::Error("Invalid card cell");
        if (page.columns && v.cell != page.card_cell(v.card)) throw pluss::Error("Invalid card cell");
      }
      for (const auto& grid : page.cards) {
        // On a layout of rows and columns each card on the page takes a cell of its own; on a flowing page it takes none.
        if (!grid.parent.empty()) continue;
        if (grid.cell > page.columns * page.rows || (page.columns && !grid.cell)) throw pluss::Error("Invalid card");
        if (page.columns && std::any_of(page.visuals.begin(), page.visuals.end(), [&](const Visual& v) { return v.cell == grid.cell && page.top(v.card) != grid.name; }))
          throw pluss::Error("Invalid card");
        if (page.columns && std::count_if(page.cards.begin(), page.cards.end(), [&](const auto& o) { return o.parent.empty() && o.cell == grid.cell; }) > 1)
          throw pluss::Error("Invalid card");
      }
      if (!page.cards_whole()) throw pluss::Error("Invalid card");
      for (const auto& v : page.visuals)   // the blocks a file gives must fit its layout and not overlap
        if (v.card.empty() && (v.merge_across > 1 || v.merge_down > 1)) page.check_merge(v.cell, v.merge_across, v.merge_down, &v);
      for (const auto& g : page.cards)
        if (g.parent.empty() && (g.merge_across > 1 || g.merge_down > 1)) page.check_merge(g.cell, g.merge_across, g.merge_down, &g);
      page.settle_cards();
      page.selected = number(entry, "selected");
      if (page.selected && page.selected >= visuals.size()) throw pluss::Error("Invalid plot selection");
    }
    if (const auto* filter = entry.get("filter"); filter && filter->scalar != "null") {
      if (page.table.empty() || required_text(*filter, "kind") != "filter")
        throw pluss::Error("Invalid page filter");
      page.filter = ProjectStep{0, StepKind::Filter, required_text(*filter, "feature"),
                                required_text(*filter, "relation"), required_text(*filter, "value")};
    }
    if (const auto* slicers = entry.get("slicers")) {
      if (slicers->kind != Json::Kind::Array || slicers->array.size() > EditorPolicy::max_slicers ||
          (!slicers->array.empty() && page.table.empty()))
        throw pluss::Error("Invalid page slicers");
      for (const auto& item : slicers->array) {
        page.slicers.push_back(ProjectStep{0, StepKind::Filter, required_text(item, "feature"),
                                           required_text(item, "relation"), required_text(item, "value")});
        if (page.slicers.back().relation != "text_in" && page.slicers.back().relation != "range" && page.slicers.back().relation != "date_range")
          throw pluss::Error("Invalid slicer");
      }
    }
    if (const auto* marks = entry.get("bookmarks")) {
      if (marks->kind != Json::Kind::Array || marks->array.size() > EditorPolicy::max_bookmarks) throw pluss::Error("Invalid bookmarks");
      const auto strings = [](const Json& list) {
        std::vector<std::string> values;
        if (list.kind != Json::Kind::Array) throw pluss::Error("Invalid bookmark");
        for (const auto& item : list.array) values.push_back(item.text());
        return values;
      };
      const auto read_step = [](const Json& item) {
        return ProjectStep{0, StepKind::Filter, required_text(item, "feature"), required_text(item, "relation"), required_text(item, "value")};
      };
      for (const auto& item : marks->array) {
        ReportPage::Bookmark mark{required_text(item, "name")};
        if (const auto* filter = item.get("filter"); filter && filter->scalar != "null") mark.filter = read_step(*filter);
        for (const auto& slicer : required(item, "slicers", Json::Kind::Array).array) mark.slicers.push_back(read_step(slicer));
        if (const auto* pick = item.get("pick"); pick && pick->scalar != "null")
          mark.pick = ReportPage::Pick{static_cast<std::size_t>(std::stoull(required_text(*pick, "visual"))), required_text(*pick, "feature"), strings(required(*pick, "values", Json::Kind::Array))};
        if (const auto* drill = item.get("drill"); drill && drill->scalar != "null")
          mark.drill = ReportPage::Drill{static_cast<std::size_t>(std::stoull(required_text(*drill, "visual"))), strings(required(*drill, "path", Json::Kind::Array))};
        page.bookmarks.push_back(std::move(mark));
      }
    }
    if (const auto* own = entry.get("defaults")) page.defaults = charts::validate_defaults(*own);
    if (entry.get("tabColour")) {
      page.tab_colour = required_text(entry, "tabColour");
      if (!page.tab_colour.empty()) (void)parse_colour(page.tab_colour);
    }
    const auto flag = [&](const char* key) {
      const auto* value = entry.get(key);
      if (!value) return false;
      if (value->kind != Json::Kind::Other || (value->scalar != "true" && value->scalar != "false"))
        throw pluss::Error("Invalid page flag");
      return value->scalar == "true";
    };
    page.hidden = flag("hidden");
    page.locked = flag("locked");
    if (const auto* flagged = entry.get("canvas"); flagged && flagged->scalar == "true") page.canvas = true;
    if (const auto* list = entry.get("panels")) {
      if (list->kind != Json::Kind::Array || list->array.size() > EditorPolicy::max_canvas_panels) throw pluss::Error("Invalid sections");
      for (const auto& item : list->array) {
        ReportPage::Panel panel{required_text(item, "name"), {static_cast<long>(number(item, "x")), static_cast<long>(number(item, "y")), static_cast<long>(number(item, "w")), static_cast<long>(number(item, "h"))}};
        if (!canvas::inside(panel.box, {0, 0, canvas::whole, canvas::whole}) || page.panel_named(panel.name)) throw pluss::Error("Invalid section");
        for (const auto& other : page.panels) if (canvas::overlaps(other.box, panel.box)) throw pluss::Error("Sections overlap");
        if (const auto* look = item.get("style")) panel.style = style::validate(*look);
        page.panels.push_back(std::move(panel));
      }
    }
    if (entry.get("heading")) page.heading = required_text(entry, "heading");
    if (const auto* links = entry.get("links")) {
      if (links->kind != Json::Kind::Array || links->array.size() > EditorPolicy::max_page_links) throw pluss::Error("Invalid page links");
      for (const auto& link : links->array) {
        const auto* carry = link.get("carry");
        const auto* icon = link.get("icon");
        if (icon && !icon->scalar.empty() && !page_icons().contains(icon->scalar)) throw pluss::Error("Invalid page link icon");
        page.links.push_back({required_text(link, "label"), required_text(link, "target"), carry ? carry->scalar : std::string(), icon ? icon->scalar : std::string()});
      }
    }
    validate_page_name(page.name);
    for (const auto& prior : pages_) if (page.name == prior.name) throw pluss::Error("Duplicate page name");
    if (page.table.empty() != page.visuals.empty())
      throw pluss::Error("Incomplete page binding");
    pages_.push_back(std::move(page));
  }
  const auto value = required_text(report, "active");
  const auto [end, ec] = std::from_chars(value.data(), value.data() + value.size(), active_page_);
  if (ec != std::errc{} || end != value.data() + value.size() || active_page_ >= pages_.size() || pages_[active_page_].hidden)
    throw pluss::Error("Invalid active page");
}

namespace {
// A file from before the sections were named "Section" holds "Container N" for each of them: every such whole value is read as "Section N".
std::string renamed_sections(std::string text) {
  constexpr std::string_view before = "\"Container ";
  for (std::size_t at = text.find(before); at != std::string::npos; at = text.find(before, at + 1)) {
    std::size_t end = at + before.size();
    while (end < text.size() && std::isdigit(static_cast<unsigned char>(text[end]))) ++end;
    if (end == at + before.size() || end >= text.size() || text[end] != '"') continue;
    text.replace(at + 1, before.size() - 1, "Section ");
  }
  return text;
}
}  // namespace

void Project::load() {
  const auto file = recovering_ ? recovery_path(file_) : file_;
  std::optional<storage::Scratch> scratch;
  if (portable_) scratch.emplace();
  auto root = JsonReader(renamed_sections(portable_ ? storage::unpack(file, scratch->root)
                                  : storage::read(file, EditorPolicy::max_project_bytes))).parse();
  if (!root || root->kind != Json::Kind::Object || !root->get("version") ||
      (root->get("version")->scalar != "1" && root->get("version")->scalar != "2" &&
       root->get("version")->scalar != "3" && root->get("version")->scalar != "4" &&
       root->get("version")->scalar != "5" && root->get("version")->scalar != "6" && root->get("version")->scalar != std::to_string(EditorPolicy::project_version)))
    throw pluss::Error("Unsupported or invalid PlussBI project version");
  // Plot widths are counted in page columns; a project written when the page had fewer is scaled to the page it has now.
  const std::size_t file_canvas = root->get("canvas") ? std::max<std::size_t>(1, std::strtoull(root->get("canvas")->scalar.c_str(), nullptr, 10)) : 6;
  const bool legacy_page = root->get("version")->scalar == "6";
  const bool has_report = legacy_page || root->get("version")->scalar == std::to_string(EditorPolicy::project_version);
  if (portable_ && !has_report) throw pluss::Error("Unsupported portable project");
  if (root->get("workspace")) set_workspace(required_text(*root, "workspace"));
  if (const auto* saved = root->get("defaults")) defaults_ = charts::validate_defaults(*saved);
  if (root->get("version")->scalar == "4" || root->get("version")->scalar == "5" || has_report) {
    if (has_report) {
      read_report(*root, legacy_page, file_canvas);
    }
    const auto& entries = required(*root, "tables", Json::Kind::Array);
    if (entries.array.size() > EditorPolicy::max_tables) throw pluss::Error("Too many workspace tables");
    auto next_nexus = pluss::bundle::Nexus(std::vector<std::pair<std::string, pluss::table::DataFrame>>{});
    std::map<std::string, TableWorkspace> loaded_tables;
    // Reading the tables is most of the start-up time, and each table is independent: read them all at once, then register them in order.
    std::vector<fs::path> sources;
    std::set<std::string> seen;
    for (const auto& item : entries.array) {
      if (item.kind != Json::Kind::Object) throw pluss::Error("Invalid workspace table");
      const auto name = required_text(item, "name");
      const auto relative = fs::path(required_text(item, "source"));
      if (!valid_table_name(name) || !seen.insert(name).second || relative.empty() || relative.is_absolute())
        throw pluss::Error("Invalid or duplicate workspace table");
      const auto entry = storage::extract_name(sources.size());
      if (portable_ && relative.string() != entry) throw pluss::Error("Invalid embedded extract");
      sources.push_back(portable_ ? scratch->root / entry : checked_source(name, relative));
      if (sources.back().extension() == ".parquet" && portable_) storage::check_parquet(sources.back());
    }
    std::vector<std::optional<pluss::table::DataFrame>> frames(sources.size());
    pluss::tils::parfor(std::int64_t{0}, static_cast<std::int64_t>(sources.size()), [&](std::int64_t i) {
      const auto& file = sources[static_cast<std::size_t>(i)];
      frames[static_cast<std::size_t>(i)].emplace(file.extension() == ".parquet" ? pluss::table::DataFrame::load_parquet(file.string())
                                                                                 : pluss::table::DataFrame::load_csv(file.string()));
    });
    for (const auto& item : entries.array) {
      if (item.kind != Json::Kind::Object) throw pluss::Error("Invalid workspace table");
      const auto name = required_text(item, "name");
      const auto relative = fs::path(required_text(item, "source"));
      if (!valid_table_name(name) || loaded_tables.contains(name) || relative.empty() || relative.is_absolute())
        throw pluss::Error("Invalid or duplicate workspace table");
      const auto entry = storage::extract_name(loaded_tables.size());
      if (portable_ && relative.string() != entry) throw pluss::Error("Invalid embedded extract");
      const auto source = portable_ ? scratch->root / entry : checked_source(name, relative);
      auto [steps, next_id] = parse_steps(required(item, "steps", Json::Kind::Array), false, true);
      // An extract inside a package is untrusted and is checked for its shape above; a table this project stored (or one the user approved) is bound by its file size.
      next_nexus = next_nexus.inject(name, std::move(*frames[loaded_tables.size()]));
      if (item.get("schema")) {
        const auto& schema = required(item, "schema", Json::Kind::Array).array;
        const auto& frame = next_nexus.frame(name);
        const auto& features = frame.features();
        if (schema.size() != features.size()) throw pluss::Error("Source columns changed: " + name);
        for (std::size_t i = 0; i < features.size(); ++i) {
          const auto& pair = schema[i].array;
          if (pair.size() != 2 || pair[0].text() != features[i] || pair[1].text() != frame.features(features[i]).ptype())
            throw pluss::Error("Source schema changed: " + name);
        }
      }
      NumberFormat number_format;
      std::map<std::string, NumberFormat> column_formats;
      if (const auto* stored = item.get("numberFormat")) number_format = parse_format(*stored);
      if (const auto* stored = item.get("columnFormats")) {
        if (stored->kind != Json::Kind::Object) throw pluss::Error("Invalid column number formats");
        for (const auto& [feature, value] : stored->object)
          column_formats.emplace(feature, parse_format(value));
      }
      auto history = [&](const char* key) {
        std::vector<std::vector<ProjectStep>> result;
        if (item.get(key)) {
          const auto& stack = required(item, key, Json::Kind::Array).array;
          if (stack.size() > EditorPolicy::max_history) throw pluss::Error("Excessive project history");
          for (const auto& snapshot : stack) {
            auto [state, id] = parse_steps(snapshot, false, true);
            next_id = std::max(next_id, id);
            result.push_back(std::move(state));
          }
        }
        return result;
      };
      auto undo = history("undo"), redo = history("redo");
      if (undo.size() + redo.size() > EditorPolicy::max_history) throw pluss::Error("Excessive undo/redo history");
      std::uint64_t preview = 0;
      if (item.get("preview")) {
        auto id = required_text(item, "preview");
        for (const auto& step : steps) if (std::to_string(step.id) == id) preview = step.id;
      }
      loaded_tables.emplace(name, TableWorkspace{portable_ ? relative : source, std::move(steps), std::move(undo), std::move(redo), next_id, preview,
                                                 std::move(number_format), std::move(column_formats)});
    }
    const auto active = required_text(*root, "activeTable");
    if (!loaded_tables.empty() && !loaded_tables.contains(active)) throw pluss::Error("Active table is missing");
    if (loaded_tables.empty() && !active.empty()) throw pluss::Error("Active table is missing");
    std::vector<Relation> loaded_relations;
    if (const auto* stored = root->get("relations")) {
      if (stored->kind != Json::Kind::Array || stored->array.size() > EditorPolicy::max_relations)
        throw pluss::Error("Invalid relations");
      for (const auto& item : stored->array) {
        if (item.kind != Json::Kind::Object) throw pluss::Error("Invalid relation");
        Relation relation{required_text(item, "left"), required_text(item, "leftKey"),
                          required_text(item, "right"), required_text(item, "rightKey")};
        if (!loaded_tables.contains(relation.left) || !loaded_tables.contains(relation.right))
          throw pluss::Error("A relation names a table that is not in the project");
        loaded_relations.push_back(std::move(relation));
      }
    }
    std::map<std::string, std::string> loaded_titles;
    if (const auto* stored = root->get("titles")) {
      if (stored->kind != Json::Kind::Object) throw pluss::Error("Invalid table titles");
      for (const auto& [name, value] : stored->object)
        if (loaded_tables.contains(name) && value.kind == Json::Kind::String && value.scalar.size() <= EditorPolicy::max_heading_length)
          loaded_titles.emplace(name, value.scalar);
    }
    std::map<std::string, Origin> loaded_origins;
    if (const auto* stored = root->get("origins")) {
      if (stored->kind != Json::Kind::Object) throw pluss::Error("Invalid table origins");
      const auto one = [](const Json& value, const char* key) { const auto* found = value.get(key); return found && found->kind == Json::Kind::String && !found->scalar.empty() ? found->scalar.front() : char(0); };
      const auto flag = [](const Json& value, const char* key, bool otherwise) { const auto* found = value.get(key); return found ? found->scalar == "true" : otherwise; };
      for (const auto& [name, value] : stored->object) {
        if (!loaded_tables.contains(name) || value.kind != Json::Kind::Object) continue;
        Origin origin{required_text(value, "location"), {}};
        auto& o = origin.options;
        if (const auto* rows = value.get("rows"); rows && std::strtoull(rows->scalar.c_str(), nullptr, 10) > 0) o.rows = std::strtoull(rows->scalar.c_str(), nullptr, 10);
        o.delimiter = one(value, "delimiter");
        if (const char mark = one(value, "decimal")) o.decimal = mark;
        o.thousands = one(value, "thousands");
        o.comment = one(value, "comment");
        if (const auto* missing = value.get("missing")) for (const auto& text : missing->array) o.missing.push_back(text.text());
        o.day_first = flag(value, "dayFirst", false);
        o.header = flag(value, "header", true);
        o.detect = flag(value, "detect", true);
        o.usual_missing = flag(value, "usualMissing", true);
        loaded_origins.emplace(name, std::move(origin));
      }
    }
    tables_ = std::move(loaded_tables);
    nexus_ = std::move(next_nexus);
    reset_view();
    relations_ = std::move(loaded_relations);
    titles_ = std::move(loaded_titles);
    origins_ = std::move(loaded_origins);
    unique_cache_.clear();
    audit_cache_.clear();
    if (!active.empty()) { activate(active); (void)evaluate(); }
    return;
  }
  const bool legacy = root->get("version")->scalar == "1";
  const bool has_kinds = root->get("version")->scalar == "3";
  const std::string source = required_text(*root, "source");
  const std::string table = required_text(*root, "table");
  const auto& steps = required(*root, "steps", Json::Kind::Array);
  auto [loaded, next_id] = parse_steps(steps, legacy, has_kinds);
  if (!source.empty()) {
    if (!valid_table_name(table) || fs::path(source).extension() != ".csv") throw pluss::Error("Invalid legacy table");
    source_ = checked_source(table, source);
    table_name_ = table;
    nexus_ = pluss::bundle::Nexus({{table_name_, pluss::table::DataFrame::load_csv(source_.string())}});
    reset_view();
  }
  steps_ = std::move(loaded);
  reset_view();
  next_id_ = next_id;
  undo_.clear();
  clear_redo();
  preview_id_ = 0;
  if (has_source()) (void)evaluate();
  if (has_source()) stash_active();
}

void Project::export_html(const fs::path& destination) const {
  if (!has_source()) throw pluss::Error("Import a CSV before exporting");
  const auto frame = evaluate();
  storage::Scratch staging(fs::absolute(destination).parent_path());
  const auto temporary = staging.root / "preview.html";
  std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
  if (!out) throw pluss::Error("Cannot write " + destination.string());
  out << "<!doctype html><html lang=\"en\"><meta charset=\"utf-8\"><title>" << html_escape(table_name_)
      << " · PlussBI</title><style>body{font:16px system-ui;background:#f7f9fc;color:#12213a;margin:4vw}"
         ".data-grid{overflow:auto;background:white;border:1px solid #dbe3ef;border-radius:12px}"
         "table{border-collapse:separate;border-spacing:0;min-width:100%;font:14px system-ui}"
         "th,td{padding:11px 16px;border-right:1px solid #d8e1ea;border-bottom:1px solid #d8e1ea;text-align:left;white-space:nowrap}"
         "th:last-child,td:last-child{border-right:0}"
         "thead th{position:sticky;top:0;background:#eaf0f8;color:#264267;font-weight:700;border-bottom:2px solid #b6c8d9}"
         "tbody tr:nth-child(even){background:#f8fafc}tbody tr:hover{background:#eef5ff}"
         ".row-number{position:sticky;left:0;background:#f1f5fa;color:#6d8099;font-variant-numeric:tabular-nums}"
         "td.numeric{text-align:right;font-variant-numeric:tabular-nums}td.null-cell{background:#fff0ee}"
         ".null-value{color:#a3554f;font-style:italic;font-weight:600}"
         ".empty-grid{text-align:center;color:#6d8099;padding:32px}"
         "</style><h1>" << html_escape(table_name_) << "</h1><p>" << frame.ncases()
      << " rows · " << frame.nfeatures() << " columns</p>"
      << grid_html(frame, EditorPolicy::export_rows, table_format_, column_formats_);
  if (frame.ncases() > EditorPolicy::export_rows)
    out << "<p>Preview limited to " << EditorPolicy::export_rows << " rows.</p>";
  out << "</html>";
  out.close();
  if (!out) throw pluss::Error("Cannot finish export");
  fs::rename(temporary, destination);
}

std::vector<std::string> Project::audience_values(const std::string& column) const {
  if (column.empty()) throw pluss::Error("Choose a column");
  for (const auto& page : pages_) {
    if (page.table.empty() || page.visuals.empty()) continue;
    const auto frame = page_tables(page, {column}, {column}).frame(page.table);
    const auto& names = frame.features();
    if (std::find(names.begin(), names.end(), column) == names.end()) throw pluss::Error("The page " + page.name + " has no column " + column);
    const auto shelf = frame.features(column);
    std::set<std::string> found;
    for (std::int64_t row = 0; row < static_cast<std::int64_t>(frame.ncases()); ++row)
      if (pluss::table::detail::valid_at(shelf, row)) found.insert(display_value(shelf, row));
    return {found.begin(), found.end()};
  }
  throw pluss::Error("Add a plot to a page before sharing");
}

void Project::share_html(const fs::path& destination, const std::string& audience_column, const std::string& audience_value) const {
  if (!has_source()) throw pluss::Error("Import a CSV before sharing");
  if (audience_column.empty() != audience_value.empty()) throw pluss::Error("Name both the column and the value an audience is made for");
  // How a KPI card is rebuilt from the file: sum of a number, count of rows, or distinct values of a column. Empty when it cannot be.
  const auto kpi_mode = [this](const ReportPage& owner, const Visual& visual) -> std::string {
    try {
      const auto frame = page_tables(owner, {visual.measure}, {}).frame(owner.table);
      const bool numeric = frame.features(visual.measure).kind() == pluss::table::ShelfKind::Series;
      const auto settings = plot_settings(owner, visual);
      if (settings.contains("kpiFormula") && !settings.at("kpiFormula").empty()) return "sum";   // the formula's column totals are kept in the file, whatever the measure is
      const auto found = settings.find("kpiAggregate");
      const std::string aggregate = found != settings.end() ? found->second : numeric ? "sum" : "distinct";
      // A total, an average, a smallest or a largest value can be rebuilt from what the file keeps for each combination of categories;
      // the middle value cannot, so a card of it is shown as it is now.
      const bool rebuilt = numeric && (aggregate == "sum" || aggregate == "mean" || aggregate == "min" || aggregate == "max");
      const bool divided = settings.contains("kpiDivideBy") && !settings.at("kpiDivideBy").empty();
      const bool leading = settings.contains("kpiTop") && !settings.at("kpiTop").empty();
      if (divided && (!rebuilt || !foreign_table(settings.at("kpiDivideBy"), owner.table, tables_names()).empty())) return {};
      if (leading && !rebuilt) return {};
      if ((aggregate == "distinct" || aggregate == "count") && !divided && !leading) return aggregate;
      return rebuilt ? aggregate : "";
    } catch (const std::exception&) { return {}; }
  };
  // A plot that counts the distinct values of its measure: the file keeps that column with every row, so the count can follow a filter.
  // The plots a shared file redraws from its totals when a filter changes; every other plot is shown as it was.
  const auto follows_filters = [](const Visual& visual) {
    static constexpr std::string_view kinds[] = {"column", "horizontal", "pie", "line", "area", "map"};
    return std::find(std::begin(kinds), std::end(kinds), visual.plot) != std::end(kinds);
  };
  // A plot of individual rows rather than of totals by category: how it reads its columns, or empty for any other plot.
  const auto row_shape = [&follows_filters](const Visual& visual) -> std::string {
    const auto& kind = plot_kind(visual.plot);
    if (!kind.on_axes() || follows_filters(visual)) return {};
    return kind.is_grid() ? "grid" : kind.is_spatial() ? "xyz" : kind.is_numeric() ? "xy" : kind.is_values() ? "values" : "cat";
  };
  const auto distinct_plot = [this, &follows_filters](const ReportPage& owner, const Visual& visual) {
    if (!follows_filters(visual)) return false;
    const auto settings = plot_settings(owner, visual);
    const auto found = settings.find("aggregate");
    try {
      const auto frame = page_tables(owner, {visual.measure}, {}).frame(owner.table);
      const bool numeric = frame.features(visual.measure).kind() == pluss::table::ShelfKind::Series;
      return found != settings.end() ? found->second == "distinct" : !numeric;
    } catch (const std::exception&) { return false; }
  };
  // The statistic a plot summarizes its measure with, and whether its numbers can only be rebuilt from the rows themselves: a middle value, or a
  // plot that plays through the values of a column, needs every row, so the file keeps them (up to a size) instead of totals.
  const auto statistic_of = [this](const ReportPage& owner, const Visual& visual) {
    const auto settings = plot_settings(owner, visual);
    const auto found = settings.find("aggregate");
    return found != settings.end() && !found->second.empty() ? found->second : std::string("sum");
  };
  const auto animation_of = [this](const ReportPage& owner, const Visual& visual) {
    const auto settings = plot_settings(owner, visual);
    const auto found = settings.find("animateBy");
    return found != settings.end() ? found->second : std::string();
  };
  const auto wants_rows = [&](const ReportPage& owner, const Visual& visual) {
    return !animation_of(owner, visual).empty() || (follows_filters(visual) && statistic_of(owner, visual) == "median");
  };
  // A pie or waterfall whose parts are columns, and a point plot with one point for each value of a column, read totals of columns over the
  // rows that pass: the file keeps those totals, not the rows.
  const auto from_totals = [this](const ReportPage& owner, const Visual& visual) {
    const auto settings = plot_settings(owner, visual);
    const auto part = [&](const char* key) { const auto found = settings.find(key); return found != settings.end() && !found->second.empty(); };
    if (visual.plot == "pie" && part("sliceColumns")) return true;
    if (visual.plot == "waterfall" && part("stepColumns")) return true;
    try {
      const auto& kind = plot_kind(visual.plot);
      return part("pointGroup") && (kind.is_numeric() || kind.is_spatial()) && !kind.drawn()->three_d;
    } catch (const std::exception&) { return false; }
  };
  const auto interactive = [this, &kpi_mode, &distinct_plot, &follows_filters, &row_shape, &statistic_of, &animation_of, &wants_rows, &from_totals](const ReportPage& owner, const Visual& visual) {
    const auto settings = plot_settings(owner, visual);
    if (visual.plot != "kpi" && reads_apart(owner, visual)) return false;   // a plot of another table's rows is shown as it was drawn
    if (from_totals(owner, visual)) return true;
    if (!setting(settings, "comparePeriod", {}).empty()) return false;   // the period before is read from every period, which the file does not keep for a plot
    if (!row_shape(visual).empty() || wants_rows(owner, visual)) {   // the file keeps every row of a small table, so these plots can follow the filters
      if (!row_shape(visual).empty() && !visual.bind.empty()) return false;
      try {
        std::vector<std::string> named;
        for (const auto* name : {&visual.group, &visual.measure, &visual.z}) if (!name->empty()) named.push_back(*name);
        const auto by = animation_of(owner, visual);
        if (!by.empty()) {   // as the editor plays it: a plot with axes, over a numeric column of its own
          const auto& kind = plot_kind(visual.plot);
          if (!kind.on_axes() || kind.is_values() || visual.plot == "pie" || kind.family.animated || kind.family.data) return false;
          if (by == visual.group || by == visual.measure || (kind.has_z() && by == visual.z)) return false;
          named.push_back(by);
        }
        const auto frame = page_tables(owner, named, {}).frame(owner.table);
        if (!by.empty()) {
          const auto& kind = plot_kind(visual.plot);
          if (frame.features(by).kind() != pluss::table::ShelfKind::Series || frame.features(visual.measure).kind() != pluss::table::ShelfKind::Series) return false;
          if (!kind.family.aggregate && !kind.is_grid())   // points are placed by their numbers
            for (const auto* name : {&visual.group, &visual.z}) if (!name->empty() && frame.features(*name).kind() != pluss::table::ShelfKind::Series) return false;
        }
        if (frame.ncases() > EditorPolicy::share_plot_rows) return false;
        if (row_shape(visual).empty() && frame.features(visual.measure).kind() != pluss::table::ShelfKind::Series && !distinct_plot(owner, visual)) return false;
        return true;
      } catch (const std::exception&) { return false; }
    }
    if (visual.plot == "kpi") return kpi_mode(owner, visual) != "";   // a card follows the filters when its number can be rebuilt from the file
    if (visual.plot == "table") {   // a summary follows the filters; a table of rows is shown as it was
      const auto summary = table_summary(settings);
      return summary.active();   // a comparison against the period before is rebuilt from the file, which keeps the period column
    }
    if (distinct_plot(owner, visual)) return true;
    static constexpr std::string_view rebuilt[] = {"sum", "mean", "min", "max", "count"};   // totals, and what is kept beside them, rebuild these
    if (std::find(std::begin(rebuilt), std::end(rebuilt), statistic_of(owner, visual)) == std::end(rebuilt)) return false;
    try {   // a text column is counted, not summed, so the file cannot hold its totals
      const auto frame = page_tables(owner, {visual.measure}, {}).frame(owner.table);
      if (frame.features(visual.measure).kind() != pluss::table::ShelfKind::Series) return false;
      if (visual.plot == "line") {   // a line draws other columns of the table beside its own, and may read each as a share of one more
        std::vector<std::string> beside;
        for (const char* key : {"compareWith", "bandLow", "bandHigh", "lineBy"})
          if (settings.contains(key) && !settings.at(key).empty()) beside.push_back(settings.at(key));
        if (settings.contains("lineMeasures"))
          for (auto& name : operations::split_list(settings.at("lineMeasures"))) beside.push_back(std::move(name));
        for (const auto& name : beside) {
          const auto other = page_tables(owner, {name}, {}).frame(owner.table);
          const auto& names = other.features();
          if (std::find(names.begin(), names.end(), name) == names.end() || other.features(name).kind() != pluss::table::ShelfKind::Series) return false;
        }
      }
    } catch (const std::exception&) { return false; }
    return follows_filters(visual);
  };
  // A page that another page shows on hover is shared too, and its totals are kept per mark of the plot that shows it.
  std::map<std::string, std::set<std::string>> hover_keys;
  for (const auto& page : pages_)
    for (const auto& visual : page.visuals)
      if (!visual.tooltip.empty() && interactive(page, visual)) {
        auto& keys = hover_keys[visual.tooltip];
        if (visual.levels.empty()) keys.insert(visual.group); else keys.insert(visual.levels.begin(), visual.levels.end());
      }
  const auto number_text = [](const pluss::table::Shelf& column, std::int64_t row) {
    if (!pluss::table::detail::valid_at(column, row)) return std::string("0");
    const auto text = display_value(column, row, true);   // every digit: the page adds these up
    try { const double value = std::stod(text); return std::isfinite(value) ? text : std::string("0"); } catch (const std::exception&) { return std::string("0"); }
  };
  bool engine_needed = false;   // some plot is redrawn in the browser, so the file carries the plot engine
  std::string pages = "[";
  for (const auto& page : pages_) {
    const bool hover_only = page.hidden && hover_keys.contains(page.name);
    if ((page.hidden && !hover_only) || page.table.empty() || page.visuals.empty()) continue;
    // The file keeps every row the page filter lets through; the slicers start where the editor left them and the reader can move them.
    std::vector<ProjectStep> filters;
    if (page.filter) filters.push_back(*page.filter);
    for (auto& step : filters) step.value = resolve(step.value);
    if (!audience_column.empty()) {
      // The restriction comes first and cannot be undone by a slicer: the rows of other audiences are gone before the file is built.
      for (const auto& visual : page.visuals)
        if (reads_apart(page, visual)) throw pluss::Error("The page " + page.name + " has a card that reads a table the restriction does not reach, so it cannot be shared for one audience");
      filters.insert(filters.begin(), ProjectStep{0, StepKind::Filter, audience_column, "text_eq", audience_value});
    }
    // A hover page is drawn for the marks of another page's plot, so it must carry that plot's columns, linked ones included.
    std::vector<std::string> hover_columns;
    if (const auto shown = hover_keys.find(page.name); shown != hover_keys.end()) hover_columns.assign(shown->second.begin(), shown->second.end());
    if (!audience_column.empty()) {
      const auto have = page_tables(page, {audience_column}, {audience_column}).frame(page.table).features();
      if (std::find(have.begin(), have.end(), audience_column) == have.end())
        throw pluss::Error("The page " + page.name + " cannot be restricted by " + audience_column + ": its table has no such column and no link leads to one");
    }
    if (!audience_column.empty()) hover_columns.push_back(audience_column);
    const auto tables = replay(page_tables(page, hover_columns, audience_column.empty() ? std::vector<std::string>{} : std::vector<std::string>{audience_column}), page.table, filters, linker());
    const auto& frame = tables.frame(page.table);
    if (!frame.ncases()) throw pluss::Error("No rows match the filter of " + page.name);
    std::vector<std::string> keys, measures;
    bool row_plots = false;   // a plot of individual rows: the file keeps the rows, numbered in table order
    std::set<std::pair<std::string, std::string>> extras;   // (present | min | max, column): what the file keeps beside the totals
    const auto add = [](std::vector<std::string>& list, const std::string& name) { if (std::find(list.begin(), list.end(), name) == list.end()) list.push_back(name); };
    std::vector<const ProjectStep*> slicers;
    for (const auto& slicer : page.slicers) { add(keys, slicer.feature); slicers.push_back(&slicer); }
    // The columns a choice parameter can switch a plot to: the file keeps each of them, so the reader's choice can redraw the plot.
    const auto options_of = [this](const Visual& visual, const char* field, const std::string& current) {
      std::vector<std::string> names{current};
      if (const auto bound = visual.bind.find(field); bound != visual.bind.end())
        if (const auto spec = parameter_specs_.find(bound->second); spec != parameter_specs_.end()) names = spec->second.options;
      return names;
    };
    for (const auto& visual : page.visuals)
      if (interactive(page, visual)) {
        const auto raw = plot_settings(page, visual, false);
        const auto divide = raw.contains(visual.plot == "kpi" ? "kpiDivideBy" : "divideBy") ? raw.at(visual.plot == "kpi" ? "kpiDivideBy" : "divideBy") : std::string();
        if (!divide.empty() && foreign_table(divide, page.table, tables_names()).empty()) add(measures, divide);
        if (visual.plot == "kpi") {
          const auto mode = kpi_mode(page, visual);
          const auto asks = [&](const std::string& name) {   // what the file keeps beside the total, so the other statistics can be rebuilt
            if (mode == "mean") extras.emplace("present", name);
            else if (mode == "min" || mode == "max") extras.emplace(mode, name);
          };
          for (const char* key : {"kpiFormula", "kpiBenchmarkFormula"})   // the columns a formula reads are totalled in the file
            if (raw.contains(key))
              for (const auto& name : formula_inputs(raw.at(key))) add(measures, name);
          for (const auto& name : raw.contains("kpiFormula") && !raw.at("kpiFormula").empty() ? std::vector<std::string>{} : options_of(visual, "measure", visual.measure)) {
            if (mode == "distinct") add(keys, name);
            else if (mode == "sum" || mode == "mean" || mode == "min" || mode == "max") { add(measures, name); asks(name); }
          }
          if (!mode.empty() && !divide.empty() && foreign_table(divide, page.table, tables_names()).empty()) asks(divide);
          if (raw.contains("kpiTop") && !raw.at("kpiTop").empty() && !mode.empty()) add(keys, raw.at("kpiTop"));
          if (raw.contains("kpiPeriod") && !raw.at("kpiPeriod").empty() && raw.contains("kpiCompare") && raw.at("kpiCompare") == "previous") add(keys, raw.at("kpiPeriod"));
          if (raw.contains("kpiCompare") && raw.at("kpiCompare") == "column")   // the benchmark's columns are totalled in the file like the headline's
            for (const char* key : {"kpiBenchmarkColumn", "kpiBenchmarkDivideBy"})
              if (raw.contains(key) && !raw.at(key).empty()) { add(measures, raw.at(key)); asks(raw.at(key)); }
          continue;
        }
        if (visual.plot == "table") {   // the group, each summarized column (numbers as totals, text as values), and the ratio's two totals
          const auto spec = table_summary(plot_settings(page, visual));
          add(keys, spec.group);
          for (const auto& name : spec.columns) {
            if (name == spec.group) continue;
            if (frame.features(name).kind() == pluss::table::ShelfKind::Series) add(measures, name); else add(keys, name);
          }
          for (const auto& ratio : spec.ratios) for (const auto& name : ratio.inputs()) add(measures, name);
          if (spec.compares()) add(keys, spec.period);
          for (const auto& name : spec.inputs()) add(measures, name);
          // A group the reader can switch with a choice is kept in every form it can take. The column its rows open into is not: its values
          // multiply the categories the file holds, so such rows keep what the editor drew.
          if (const auto bound = raw.find("tableGroup"); bound != raw.end() && !bound->second.empty() && bound->second.front() == '@')
            if (const auto choice = parameter_specs_.find(bound->second.substr(1)); choice != parameter_specs_.end())
              for (const auto& option : choice->second.options) add(keys, option);
          continue;
        }
        if (from_totals(page, visual)) {   // the totals of the columns it reads, and the column that makes its points
          const auto each = raw.find("pointGroup");
          if (each != raw.end() && !each->second.empty()) {
            add(keys, each->second);
            for (const std::string* name : {&visual.group, &visual.measure, &visual.z})
              if (!name->empty() && frame.features(*name).kind() == pluss::table::ShelfKind::Series) add(measures, *name);
            for (const char* by : {"pointXBy", "pointYBy"})
              if (const auto found = raw.find(by); found != raw.end() && !found->second.empty()) add(measures, found->second);
          }
          for (const char* key : {"sliceColumns", "stepColumns"})
            if (const auto parts = raw.find(key); parts != raw.end())
              for (const auto& name : operations::split_list(parts->second))
                if (frame.features(name).kind() == pluss::table::ShelfKind::Series) add(measures, name);
          continue;
        }
        if (const auto by = animation_of(page, visual); !by.empty()) { add(keys, by); row_plots = true; }   // a plot that plays through a column keeps its rows
        if (wants_rows(page, visual)) row_plots = true;
        if (const auto shape = row_shape(visual); !shape.empty()) {   // the columns a plot of rows reads, kept row by row
          row_plots = true;
          if (shape == "grid") { add(keys, visual.group); add(keys, visual.z); add(measures, visual.measure); }
          else {
            if (shape != "values") add(keys, visual.group);
            add(keys, visual.measure);
            if (shape == "xyz") add(keys, visual.z);
          }
          continue;
        }
        for (const auto& name : options_of(visual, "group", visual.group)) add(keys, name);
        for (const auto& level : visual.levels) add(keys, level);
        // Beside the totals, what the plot's statistic needs: how many rows had a value (mean, count), or the smallest or largest value.
        const auto statistic = statistic_of(page, visual);
        const auto keep = [&](const std::string& name) {
          if (statistic == "mean" || statistic == "count") extras.emplace("present", name);
          else if (statistic == "min" || statistic == "max") extras.emplace(statistic, name);
        };
        if (!divide.empty() && foreign_table(divide, page.table, tables_names()).empty()) keep(divide);
        for (const auto& name : options_of(visual, "measure", visual.measure)) {
          // A number is summed, so the file keeps its totals; any other column is counted by its distinct values, so the file keeps the column.
          const auto& names = frame.features();
          if (std::find(names.begin(), names.end(), name) == names.end()) throw pluss::Error("Unknown column: " + name);
          if (frame.features(name).kind() == pluss::table::ShelfKind::Series && !(visual.bind.empty() && distinct_plot(page, visual))) { add(measures, name); keep(name); } else add(keys, name);
        }
        // A pie or waterfall whose parts are columns reads the total of each ticked column.
        for (const char* key : {"sliceColumns", "stepColumns"})
          if (const auto parts = raw.find(key); parts != raw.end())
            for (const auto& name : operations::split_list(parts->second))
              if (frame.features(name).kind() == pluss::table::ShelfKind::Series) add(measures, name);
        if (visual.plot == "line")   // the columns a line draws beside its own, each summarized the same way
          {
            for (const char* key : {"compareWith", "bandLow", "bandHigh", "lineBy"}) {
              const auto other = raw.find(key);
              if (other != raw.end() && !other->second.empty()) { add(measures, other->second); keep(other->second); }
            }
            if (const auto more = raw.find("lineMeasures"); more != raw.end())
              for (const auto& name : operations::split_list(more->second)) { add(measures, name); keep(name); }
          }
      }
    if (hover_keys.contains(page.name)) for (const auto& key : hover_keys.at(page.name)) add(keys, key);
    // A button that carries a column's picked value to this page needs that column here.
    for (const auto& other : pages_)
      for (const auto& link : other.links)
        if (link.target == page.name && !link.carry.empty()) {
          const auto& names = frame.features();
          if (std::find(names.begin(), names.end(), link.carry) == names.end()) throw pluss::Error("The page " + page.name + " has no column " + link.carry);
          add(keys, link.carry);
        }
    // The columns a heading names, between braces: the file keeps them, so the heading can follow the page's filters.
    for (std::size_t open = page.heading.find('{'); open != std::string::npos; open = page.heading.find('{', open + 1)) {
      const auto close = page.heading.find('}', open);
      if (close == std::string::npos) break;
      const auto name = page.heading.substr(open + 1, close - open - 1);
      const auto& names = frame.features();
      if (std::find(names.begin(), names.end(), name) == names.end()) throw pluss::Error("The heading of " + page.name + " names an unknown column: " + name);
      add(keys, name);
    }
    if (row_plots) {
      add(keys, EditorPolicy::share_row_key);
      if (measures.empty()) measures.push_back(EditorPolicy::share_row_key);   // the numbers of the rows stand in for the totals
    }
    // A page that only counts distinct values has no total to keep, so the file keeps one number column for the row counts.
    if (measures.empty() && !keys.empty())
      for (const auto& name : frame.features())
        if (frame.features(name).kind() == pluss::table::ShelfKind::Series && std::find(keys.begin(), keys.end(), name) == keys.end()) { measures.push_back(name); break; }
    std::string cube = "null", slicer_list = "[";
    if (!measures.empty()) {
      // A column that is both a key (a slicer) and a measure is summed from a copy, so the two do not share a name.
      auto source = frame;
      if (row_plots) {
        std::vector<double> numbers(static_cast<std::size_t>(frame.ncases()));
        std::iota(numbers.begin(), numbers.end(), 1.0);
        source = source.assign(EditorPolicy::share_row_key, pluss::Series(pluss::make_series(numbers, {frame.ncases()})));
      }
      // A page of cards alone has no category to group by: every row falls in one group, kept under a column of its own.
      if (keys.empty()) {
        keys.push_back("All rows");
        source = source.assign(keys.front(), pluss::series::full({frame.ncases()}, 0.0, pluss::ScalarType::Float64));
      }
      std::vector<std::string> summed = measures;
      for (auto& name : summed)
        if (std::find(keys.begin(), keys.end(), name) != keys.end()) {
          const auto copy = name + EditorPolicy::joined_column_suffix + "sum";
          source = source.assign(copy, source.features(name));
          name = copy;
        }
      std::vector<std::string> columns = keys;
      columns.insert(columns.end(), summed.begin(), summed.end());
      pluss::table::DataFrame::GroupOptions options;
      options.dropnull = false;   // a missing category still carries its rows, for the plots that do not group by it
      options.sort = false;   // categories keep the order the data gives them, as the editor draws them
      const auto grouped = source.features(columns).group(options).by(keys);
      const auto sums = grouped.sum(summed);
      const auto counts = grouped.count(summed.front());
      if (static_cast<std::size_t>(sums.ncases()) > EditorPolicy::share_max_rows)
        throw pluss::Error("Page " + page.name + " has " + std::to_string(sums.ncases()) + " combinations of its categories, over the " +
                           std::to_string(EditorPolicy::share_max_rows) + " a shared file holds. Remove a slicer or a plot with many categories.");
      std::vector<pluss::table::Shelf> key_shelves, sum_shelves;
      const auto& out_names = sums.features();   // the keys, then one summed column per measure, in the order asked
      if (out_names.size() != keys.size() + measures.size()) throw pluss::Error("Cannot summarise page " + page.name);
      for (std::size_t i = 0; i < keys.size(); ++i) key_shelves.push_back(sums.features(out_names[i]));
      for (std::size_t i = 0; i < measures.size(); ++i) sum_shelves.push_back(sums.features(out_names[keys.size() + i]));
      const auto count_shelf = counts.features(counts.features().back());
      // A group where a measure is missing in every row has no total for it: the file says so with null, not with a zero.
      std::vector<pluss::table::Shelf> present_shelves;
      for (const auto& name : summed) {
        const auto present = grouped.count(name);
        present_shelves.push_back(present.features(present.features().back()));
      }
      // Beside the totals: the count of rows that have a value (for an average), and the smallest or largest value of a group.
      std::vector<std::pair<std::string, std::string>> extra_list(extras.begin(), extras.end());
      std::vector<pluss::table::Shelf> extra_shelves;
      std::string extra_json;
      for (const auto& [kind, name] : extra_list) {
        const auto at = static_cast<std::size_t>(std::find(measures.begin(), measures.end(), name) - measures.begin());
        if (at >= measures.size()) throw pluss::Error("Cannot summarise " + name + " on page " + page.name);
        if (kind == "present") extra_shelves.push_back(present_shelves[at]);
        else {
          const auto result = kind == "min" ? grouped.min(summed[at]) : grouped.max(summed[at]);
          extra_shelves.push_back(result.features(result.features().back()));
        }
        extra_json += (extra_json.empty() ? "" : ",") + std::string("{\"kind\":") + json_string(kind) + ",\"column\":" + json_string(name) + "}";
      }
      cube = "{\"keys\":" + string_list_json(keys) + ",\"measures\":" + string_list_json(measures) + ",\"extras\":[" + extra_json + "],\"rows\":[";
      std::vector<bool> key_number;   // a numeric key is written as a number, so a range slicer compares numbers
      for (const auto& shelf : key_shelves) key_number.push_back(shelf.kind() == pluss::table::ShelfKind::Series);
      for (std::int64_t row = 0; row < sums.ncases(); ++row) {
        cube += row ? ",[" : "[";
        for (std::size_t k = 0; k < keys.size(); ++k)
          cube += (k ? "," : "") + (!pluss::table::detail::valid_at(key_shelves[k], row) ? std::string("null") :
                                    key_number[k] ? number_text(key_shelves[k], row) : json_string(display_value(key_shelves[k], row)));
        for (std::size_t i = 0; i < sum_shelves.size(); ++i)
          cube += "," + (number_text(present_shelves[i], row) == "0" ? std::string("null") : number_text(sum_shelves[i], row));
        cube += "," + number_text(count_shelf, row);
        for (const auto& shelf : extra_shelves) cube += "," + (pluss::table::detail::valid_at(shelf, row) ? number_text(shelf, row) : std::string("null"));
        cube += "]";
      }
      cube += "]}";
      for (const auto* slicer : slicers) {
        const auto shelf = sums.features(out_names[std::find(keys.begin(), keys.end(), slicer->feature) - keys.begin()]);
        slicer_list += (slicer_list.size() > 1 ? "," : "") + std::string("{\"column\":") + json_string(slicer->feature);
        slicer_list += ",\"start\":" + json_string(slicer->value.substr(0, slicer->relation == "text_in" ? slicer->value.find(EditorPolicy::list_separator) : std::string::npos));
        if (slicer->relation == "range" || slicer->relation == "date_range") {   // a date range compares the calendar days, written year-month-day
          slicer_list += std::string(",\"range\":true") + (slicer->relation == "date_range" ? ",\"date\":true" : "") + "}";
          continue;
        }
        std::set<std::string> values;
        for (std::int64_t row = 0; row < sums.ncases(); ++row)
          if (pluss::table::detail::valid_at(shelf, row)) values.insert(display_value(shelf, row));
        std::vector<std::string> ordered(values.begin(), values.end());
        if (shelf.kind() == pluss::table::ShelfKind::Series)   // numbers keep their numeric order: 2 before 10
          std::stable_sort(ordered.begin(), ordered.end(), [](const std::string& a, const std::string& b) { return std::stod(a) < std::stod(b); });
        slicer_list += ",\"values\":" + string_list_json(ordered) + "}";
      }
    }
    slicer_list += "]";
    const auto& workspace = tables_.at(page.table);
    const FormatOf format_of = [&](const std::string& column) {
      return page.table == table_name_ ? effective_format(table_format_, column_formats_, column)
                                       : effective_format(workspace.table_format, workspace.column_formats, column);
    };
    const auto table_json = [&](const ReportPage& owner, const Visual& visual) -> std::string {
      if (visual.plot != "table") return "null";
      const auto settings = plot_settings(owner, visual);
      const auto spec = table_summary(settings);
      if (!spec.active()) return "null";
      const auto labels = column_labels(settings);
      std::string columns = "[";
      for (const auto& label : spec.labels()) {
        const auto* made = spec.ratio_named(label);
        const bool ratio = made != nullptr;
        const auto* change_of = spec.percent_source(label);
        const auto* delta_of = spec.delta_named(label);
        std::string kind = label == spec.group ? "group" : ratio ? "ratio" : change_of ? "percent" : delta_of ? "delta"
                         : frame.features(label).kind() == pluss::table::ShelfKind::Series ? "sum" : "distinct";
        const NumberFormat format = ratio ? made->format() : change_of ? spec.percent_format() : delta_of ? delta_of->format()
                                  : kind == "group" || kind == "distinct" ? NumberFormat{} : in_table_unit(format_of(label), settings);
        const auto named = labels.find(label);
        columns += (columns.size() > 1 ? "," : "") + std::string("{\"name\":") + json_string(label) + ",\"label\":" + json_string(named == labels.end() ? label : named->second) +
                   ",\"kind\":" + json_string(kind) + (ratio ? ",\"formula\":" + json_string(made->expression) : change_of ? ",\"source\":" + json_string(*change_of) : delta_of ? ",\"source\":" + json_string(delta_of->name) : std::string()) +
                   ",\"format\":" + format_json(format) + "}";
      }
      std::string statement_json = "[";
      for (const auto& line : spec.lines) {
        NumberFormat percent;
        percent.style = "percent";
        percent.decimals = EditorPolicy::ratio_percent_decimals;
        statement_json += std::string(statement_json.size() > 1 ? "," : "") + "{\"label\":" + json_string(line.label) + ",\"formula\":" + json_string(line.expression) +
                          ",\"percent\":" + (line.percent ? "true" : "false") + ",\"rate\":" + (line.rate ? "true" : "false") + ",\"format\":" + format_json(statement_format(line, percent, format_of(line.inputs().front()))) + "}";
      }
      statement_json += "]";
      const auto* unit = find_number_scale(setting(settings, "tableUnit", "none"));
      if (!unit) throw pluss::Error("Choose a unit: none, thousands, millions or billions");
      const auto places = setting(settings, "tableRatioPlaces", "").empty() ? EditorPolicy::ratio_decimals : std::stoi(setting(settings, "tableRatioPlaces", ""));
      const auto head = [&](const std::string& fixed) { const auto at = labels.find(fixed); return json_string(at == labels.end() ? fixed : at->second); };
      const std::string statement_look = ",\"unit\":" + std::to_string(unit->divisor) + ",\"places\":" + std::to_string(places) + ",\"plain\":" +
                                         (setting(settings, "tableChangeStyle", "percent") == "number" ? "true" : "false") + ",\"heads\":[" + head("Line") + "," + head("Change") + "," + head("Change %") + "]";
      return "{\"lines\":" + statement_json + statement_look + ",\"change\":" + (spec.change ? "true" : "false") + ",\"previous\":" + (spec.previous ? "true" : "false") + ",\"benchmark\":" + json_string(spec.benchmark) + ",\"columns\":" + columns + "],\"ratios\":" + std::to_string(spec.ratios.size()) +
             ",\"sort\":" + json_string(setting(settings, "tableSort", "")) + ",\"descending\":" + (setting(settings, "tableDescending", "false") == "true" ? "true" : "false") +
             ",\"limit\":" + std::to_string(std::min<std::int64_t>(std::stoll(setting(settings, "tableLimit", std::to_string(EditorPolicy::table_default_rows))), EditorPolicy::table_max_rows)) +
             ",\"labels\":" + [&] { std::string out = "{"; for (const auto& [column, text] : labels) out += (out.size() > 1 ? "," : "") + json_string(column) + ":" + json_string(text); return out + "}"; }() +
             ",\"period\":" + json_string(spec.compares() ? spec.period : std::string()) + ",\"order\":" + json_string(setting(settings, "tableOrder", "")) + ",\"totals\":" + json_string(setting(settings, "tableTotals", "none")) +
             ",\"totalShown\":" + (setting(settings, "tableTotalShown", "false") == "true" ? "true" : "false") +
             ",\"bindings\":" + [&] {
               std::string out = "{";
               const auto raw_settings = plot_settings(owner, visual, false);
               for (const char* field : {"tableGroup", "tableGroup2", "tableCompare"})
                 if (const auto bound = raw_settings.find(field); bound != raw_settings.end() && !bound->second.empty() && bound->second.front() == '@')
                   out += (out.size() > 1 ? "," : "") + json_string(field) + ":" + json_string(bound->second.substr(1));
               return out + "}";
             }() +
             ",\"fill\":" + (setting(settings, "tableFill", "false") == "true" ? "true" : "false") + ",\"visible\":" + std::to_string(visible_rows(settings)) + ",\"cf\":" + cell_rule_json(settings) + ",\"cf2\":" + cell_rule_json(settings, "2") + ",\"cf3\":" + cell_rule_json(settings, "3") + ",\"cf4\":" + cell_rule_json(settings, "4") + ",\"child\":" + json_string(setting(settings, "tableGroup2", "")) + "}";
    };
    // The look of a plot's card: its background and ink, a coloured top edge and a folded corner, as the settings of the plot resolve them.
    const auto style_json = [&](const ReportPage& owner, const Visual& visual) -> std::string {
      const auto settings = plot_settings(owner, visual);
      const auto on = [&](const char* flag, const char* colour, const char* fallback) { return setting(settings, flag, "false") == "true" ? setting(settings, colour, fallback) : std::string(); };
      return "{\"background\":" + json_string(setting(settings, "background", "")) + ",\"ink\":" + json_string(setting(settings, "ink", "")) +
             ",\"edge\":" + json_string(on("cardEdge", "cardEdgeColour", "#2f7de1")) + ",\"edgeSide\":" + json_string(setting(settings, "cardEdgeSide", "top")) + ",\"fold\":" + json_string(on("cardFold", "cardFoldColour", "#1d3f73")) +
             ",\"solo\":" + (setting(settings, "cardSolo", "false") == "true" ? "true" : "false") +
             ",\"border\":" + json_string(setting(settings, "cardBorder", "thin")) + ",\"borderColour\":" + json_string(setting(settings, "cardBorderColour", "")) +
             ",\"align\":" + json_string(setting(settings, "cardAlign", "centre")) + ",\"cardInk\":" + json_string(setting(settings, "cardInk", "")) +
             ",\"font\":" + json_string(setting(settings, "cardFont", "default")) + "}";
    };
    // The title a plot has until it is given one: "measure by group" when both are chosen, the one that is chosen when only
    // one is, and the table's name for a plot that shows whole rows.
    const auto default_caption = [](const ReportPage& shown, const Visual& visual) {
      if (!visual.measure.empty() && !visual.group.empty()) return visual.measure + " by " + visual.group;
      if (!visual.measure.empty()) return visual.measure;
      if (!visual.group.empty()) return visual.group;
      return shown.table;
    };
    std::string list = "[";
    for (const auto& visual : page.visuals) {
      const bool live = interactive(page, visual);
      const auto own_settings = plot_settings(page, visual, false);
      // A ranked plot the visual gives no limit for is drawn as the editor draws it: the largest categories, twenty of them, in the order the data gives.
      const auto shared_settings = plot_settings(page, visual);
      const auto ranked = [&] { try { const auto& k = plot_kind(visual.plot); return k.family.aggregate && k.order == PlotOrder::Top; } catch (const std::exception&) { return false; } }();
      const auto shared_order = shared_settings.contains("order") ? shared_settings.at("order") : std::string("data");
      const auto shared_limit = shared_settings.contains("limit") && !shared_settings.at("limit").empty() ? std::stoi(shared_settings.at("limit")) : static_cast<int>(ranked ? EditorPolicy::preview_rows : 0);
      std::string summary = "null", rest = "null";
      // A plot that follows the filters is redrawn by the page when one is used; with none used it is the picture the editor shows,
      // so the shared page opens looking exactly as the editor does.
      if (live && visual.plot != "kpi" && visual.plot != "table") {
        engine_needed = true;   // redrawn in the browser when a filter changes
        try {
          auto drawn_settings = plot_settings(page, visual);
          carry_levels(drawn_settings, visual);
          rest = report_summary(frame, visual.group, visual.measure, visual.z, format_of(visual.measure), visual.colour, plot_kind(visual.plot),
                                drawn_settings, format_of);
        } catch (const std::exception&) { rest = "null"; }
      }
      if (!live) {
        try {
          auto drawn_settings = plot_settings(page, visual);
          carry_levels(drawn_settings, visual);
          summary = report_summary(frame, visual.group, visual.measure, visual.z, format_of(visual.measure), visual.colour, plot_kind(visual.plot),
                                   drawn_settings, format_of);
        } catch (const std::exception&) { summary = "{}"; }
      }
      list += (list.size() > 1 ? "," : "") + std::string("{\"plot\":") + json_string(visual.plot) + ",\"group\":" + json_string(visual.group) +
              ",\"measure\":" + json_string(visual.measure) + ",\"z\":" + json_string(visual.z) + ",\"rowPlot\":" +
              (live && !row_shape(visual).empty() && !from_totals(page, visual) ? "{\"shape\":" + json_string(row_shape(visual)) + ",\"sort\":" + (plot_kind(visual.plot).order == PlotOrder::ByX ? "true" : "false") +
                ",\"limit\":" + std::to_string(plot_kind(visual.plot).family.single || plot_kind(visual.plot).is_grid() ? 0 : EditorPolicy::plot_rows) + "}" : std::string("null")) + ",\"colour\":" + json_string(visual.colour) + ",\"style\":" + style_json(page, visual) +
              ",\"rest\":" + rest + ",\"caption\":" + json_string(visual.settings.contains("title") ? visual.settings.at("title") : default_caption(page, visual)) +
              ",\"panel\":" + json_string(visual.panel) + ",\"bx\":" + std::to_string(visual.box.x) + ",\"by\":" + std::to_string(visual.box.y) + ",\"bw\":" + std::to_string(visual.box.w) + ",\"bh\":" + std::to_string(visual.box.h) + ",\"aspect\":" + std::to_string(canvas_aspect_of(page, visual, canvas_ratio()).value_or(0.0)) + pockets_json(visual.style, visual.pockets) +
              ",\"cell\":" + std::to_string(visual.cell) + ",\"width\":" + std::to_string(visual.width) + ",\"height\":" + std::to_string(visual.height) + ",\"card\":" + json_string(visual.card) + ",\"slot\":" + std::to_string(visual.slot) + ",\"across\":" + std::to_string(visual.across) + ",\"down\":" + std::to_string(visual.down) + ",\"mergeAcross\":" + std::to_string(visual.merge_across) + ",\"mergeDown\":" + std::to_string(visual.merge_down) + ",\"interactive\":" + (live ? "true" : "false") + ",\"levels\":" + string_list_json(live && visual.levels.size() > 1 ? visual.levels : std::vector<std::string>{}) +
              ",\"stat\":" + json_string(live ? statistic_of(page, visual) : std::string("sum")) + ",\"animate\":" + (live && !animation_of(page, visual).empty() ?
                "{\"by\":" + json_string(animation_of(page, visual)) + ",\"pad\":" + std::to_string(EditorPolicy::animate_pad) + ",\"stepMs\":" + std::to_string(EditorPolicy::race_step_ms) +
                ",\"maxFrames\":" + std::to_string(EditorPolicy::animate_max_frames) + "}" : std::string("null")) + ",\"overlays\":" + (live && visual.plot == "line" ? "{\"compare\":" + json_string(setting(shared_settings, "compareWith", {})) +
                ",\"low\":" + json_string(setting(shared_settings, "bandLow", {})) + ",\"high\":" + json_string(setting(shared_settings, "bandHigh", {})) + ",\"by\":" + json_string(setting(shared_settings, "lineBy", {})) + ",\"more\":" + strings_json(operations::split_list(setting(shared_settings, "lineMeasures", {}))) + "}" : std::string("null")) +
              ",\"order\":" + json_string(shared_order) + ",\"limit\":" + std::to_string(shared_limit) + ",\"settings\":" + pluss::bi::detail::json_object({own_settings.begin(), own_settings.end()}) + ",\"distinct\":" + (live && distinct_plot(page, visual) ? "true" : "false") + ",\"format\":" + format_json(visual.plot == "kpi" ? kpi_format(format_of(visual.measure), own_settings) : format_of(visual.measure)) + ",\"bind\":" + pluss::bi::detail::json_object({visual.bind.begin(), visual.bind.end()}) +
              ",\"auto\":" + (visual.settings.contains("title") ? "false" : "true") +
              ",\"scale\":" + (own_settings.contains(visual.plot == "kpi" ? "kpiScale" : "scale") && !own_settings.at(visual.plot == "kpi" ? "kpiScale" : "scale").empty() ? json_string(own_settings.at(visual.plot == "kpi" ? "kpiScale" : "scale")) : std::string("null")) +
              ",\"divide\":" + (own_settings.contains(visual.plot == "kpi" ? "kpiDivideBy" : "divideBy") && !own_settings.at(visual.plot == "kpi" ? "kpiDivideBy" : "divideBy").empty() ? json_string(own_settings.at(visual.plot == "kpi" ? "kpiDivideBy" : "divideBy")) : std::string("null")) +
              ",\"kpi\":" + (live && visual.plot == "kpi" ? [&] {
                const auto text = [&](const char* key, const char* fallback = "") { return json_string(own_settings.contains(key) ? own_settings.at(key) : std::string(fallback)); };
                return "{\"mode\":" + json_string(kpi_mode(page, visual)) + ",\"compare\":" + text("kpiCompare", "target") + ",\"period\":" + text("kpiPeriod") +
                       ",\"display\":" + text("kpiDisplay", "number") + ",\"gaugeMin\":" + text("gaugeMin", "0") + ",\"gaugeMax\":" + text("gaugeMax") +
                       ",\"leader\":" + text("kpiTop") + ",\"trend\":" + std::string(own_settings.contains("kpiTrend") && own_settings.at("kpiTrend") == "true" ? "true" : "false") + ",\"target\":" + text("kpiTarget") + ",\"better\":" + text("kpiBetter", "higher") + ",\"formula\":" + text("kpiFormula") + ",\"benchmarkFormula\":" + text("kpiBenchmarkFormula") + ",\"benchmark\":" + text("kpiBenchmarkColumn") + ",\"benchmarkOver\":" + text("kpiBenchmarkDivideBy") + "}"; }() : std::string("null")) + ",\"table\":" + (live ? table_json(page, visual) : std::string("null")) + ",\"hover\":" + json_string(live && report_flag("hoverPages") ? visual.tooltip : std::string()) + ",\"summary\":" + summary + "}";
    }
    list += "]";
    std::set<std::string> used;   // the parameters this page's plots read
    for (const auto& visual : page.visuals) {
      if (!interactive(page, visual)) continue;   // a plot drawn once, as it stands, cannot follow a reader's choice, so the file offers none for it
      for (const auto& [field, name] : visual.bind) used.insert(name);
      for (const auto& [key, value] : plot_settings(page, visual, false))
        if (value.size() > 1 && value.front() == '@' && parameters_.contains(value.substr(1))) used.insert(value.substr(1));
    }
    std::string params;
    for (const auto& name : used) {
      const auto spec = parameter_specs_.find(name);
      std::string options;
      if (spec != parameter_specs_.end()) for (const auto& option : spec->second.options) options += (options.empty() ? "" : ",") + json_string(option);
      params += (params.empty() ? "" : ",") + std::string("{\"name\":") + json_string(name) + ",\"value\":" + json_string(parameters_.at(name)) + ",\"kind\":" +
                json_string(spec == parameter_specs_.end() ? "text" : spec->second.kind) + ",\"options\":[" + options + "]" +
                (spec != parameter_specs_.end() && spec->second.kind == "number" ? ",\"low\":" + std::to_string(spec->second.low) + ",\"high\":" + std::to_string(spec->second.high) + ",\"step\":" + std::to_string(spec->second.step) : std::string()) + "}";
    }
    pages += (pages.size() > 1 ? "," : "") + std::string("{\"name\":") + json_string(page.name) + ",\"params\":[" + params + "],\"heading\":" + json_string(page.heading) + ",\"links\":" + [&] {
                std::string list = "[";
                for (const auto& link : page.links)
                  list += (list.size() > 1 ? "," : "") + std::string("{\"label\":") + json_string(link.label) + ",\"target\":" + json_string(link.target) + ",\"carry\":" + json_string(link.carry) + ",\"icon\":" + json_string(link.icon) + "}";
                return list + "]"; }() + ",\"hoverOnly\":" + (hover_only ? "true" : "false") + ",\"cube\":" + cube +
             ",\"view\":" + [&] {   // the canvas as the editor draws it, for the page's saved slicers; a file for one audience keeps its rows to itself
               if (!audience_column.empty()) return std::string("null");
               const auto view = page_view_json(static_cast<std::size_t>(&page - pages_.data()));
               return view.empty() ? std::string("null") : "{" + view.substr(1) + ",\"at\":" + std::to_string(&page - pages_.data()) + "}"; }() +
             ",\"views\":" + [&] {   // each saved bookmark is a button that sets the slicers as they were saved
               std::string list = "[";
               for (const auto& mark : page.bookmarks) {
                 std::string set = "[";
                 for (const auto& step : mark.slicers)
                   set += (set.size() > 1 ? "," : "") + std::string("{\"column\":") + json_string(step.feature) + ",\"relation\":" + json_string(step.relation) + ",\"value\":" + json_string(step.value.substr(0, step.value.find(EditorPolicy::list_separator))) + "}";
                 list += (list.size() > 1 ? "," : "") + std::string("{\"name\":") + json_string(mark.name) + ",\"slicers\":" + set + "]}";
               }
               return list + "]"; }() +
             ",\"slicers\":" + slicer_list + ",\"columns\":" + std::to_string(page.columns) + ",\"rows\":" + std::to_string(page.rows) +
             ",\"canvas\":" + std::string(page.canvas ? "true" : "false") + ",\"stageAspect\":" + std::to_string(canvas_ratio()) + ",\"panels\":[" + [&] {
               std::string list;
               for (const auto& p : page.panels)
                 list += (list.empty() ? "" : ",") + std::string("{\"name\":") + json_string(p.name) + ",\"x\":" + std::to_string(p.box.x) + ",\"y\":" + std::to_string(p.box.y) + ",\"w\":" + std::to_string(p.box.w) + ",\"h\":" + std::to_string(p.box.h) + ",\"style\":" + settings_json(p.style) + "}";
               return list; }() + "]" +
             ",\"weightColumns\":" + json_string(page.column_weights) + ",\"rowHeights\":" + json_string(page.row_heights) + ",\"cards\":[" + [&] {
               std::string cards;
               for (const auto& grid : page.cards)
                 cards += (cards.empty() ? "" : ",") + std::string("{\"name\":") + json_string(grid.name) + ",\"columns\":" + std::to_string(grid.columns) +
                          ",\"rows\":" + std::to_string(grid.rows) + ",\"at\":" + std::to_string(grid.at) + ",\"cell\":" + std::to_string(grid.cell) + ",\"heights\":" + json_string(grid.heights) + ",\"weights\":" + json_string(grid.weights) + ",\"space\":" + json_string(grid.space) + (grid.parent.empty() ? std::string() : ",\"parent\":" + json_string(grid.parent) + ",\"slot\":" + std::to_string(grid.slot)) +
                          (grid.direction.empty() ? std::string() : ",\"direction\":" + json_string(grid.direction)) +
                          ",\"mergeAcross\":" + std::to_string(grid.merge_across) + ",\"mergeDown\":" + std::to_string(grid.merge_down) + "}";
               return cards; }() + "],\"visuals\":" + list + "}";
  }
  pages += "]";
  if (pages == "[]") throw pluss::Error("Add a plot to a page before sharing");
  std::string data = "{\"rowKey\":" + json_string(EditorPolicy::share_row_key) + ",\"interactions\":{\"hint\":" + std::string(report_flag("shareHint") ? "true" : "false") + ",\"crossFilter\":" + std::string(report_flag("crossFilter") ? "true" : "false") + ",\"drillClick\":" + (report_flag("drillClick") ? "true" : "false") + ",\"resetOnSlicer\":" + (report_flag("resetOnSlicer") ? "true" : "false") + "},\"layout\":" + json_string(report_settings_.count("layout") ? report_settings_.at("layout") : "top") + ",\"theme\":" + json_string(report_settings_.count("theme") ? report_settings_.at("theme") : "Navy") + ",\"colours\":{\"head\":" + json_string(report_settings_.count("headerColour") ? report_settings_.at("headerColour") : "") + ",\"panel\":" + json_string(report_settings_.count("panelColour") ? report_settings_.at("panelColour") : "") + ",\"accent\":" + json_string(report_settings_.count("accentColour") ? report_settings_.at("accentColour") : "") + "},\"hoverPlots\":" + std::to_string(EditorPolicy::max_hover_plots) + ",\"icons\":" + pluss::bi::detail::json_object({page_icons().begin(), page_icons().end()}) + ",\"canvas\":" + (audience_column.empty() ? "{\"report\":" + pages_json(true) + ",\"layout\":" + canvas_layout_json() + "}" : std::string("null")) + ",\"pages\":" + pages + "}";
  for (std::size_t at = 0; (at = data.find("</", at)) != std::string::npos; at += 2) data.replace(at, 2, "<\\/");
  std::string head = share_head;
  for (std::size_t at = 0; (at = head.find("@TITLE@", at)) != std::string::npos;) { const auto title = html_escape(file_.stem().string()); head.replace(at, 7, title); at += title.size(); }
  storage::Scratch staging(fs::absolute(destination).parent_path());
  const auto temporary = staging.root / "dashboard.html";
  std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
  if (!out) throw pluss::Error("Cannot write " + destination.string());
  out << head << data << "</script>\n";
  // The canvas as the editor draws it: its drawing code, its style sheet and its icons, each in a script of its own.
  if (audience_column.empty())
    out << "<script type=\"text/plain\" id=\"viewer-css\">" << editor_assets::viewer_css << "</script>\n<script type=\"text/plain\" id=\"viewer-icons\">"
        << editor_assets::viewer_icons << "</script>\n<script>" << editor_assets::viewer_js << "</script>\n";
  if (engine_needed)
    out << "<script type=\"text/plain\" id=\"engine-wasm\">" << editor_assets::engine_wasm << "</script>\n<script>" << editor_assets::engine_js << "</script>\n";
  out << std::string_view(share_tail).substr(std::string_view("</script>\n").size());
  out.close();
  if (!out) throw pluss::Error("Cannot finish the shared file");
  fs::rename(temporary, destination);
}

} // namespace pluss::bi::editor
