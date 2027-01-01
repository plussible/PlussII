#pragma once
// One plot request as the browser sends it: JSON in, the SVG the editor would draw out. The WebAssembly module and the editor's
// tests both call draw_request.
#include <BI_tools/Json.h>
#include <BI_tools/PlotPicture.h>

#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

namespace pluss::bi::editor::engine {
namespace detail {

inline std::vector<double> numbers(const Json* list) {
  std::vector<double> values;
  if (!list) return values;
  for (const auto& item : list->array)
    values.push_back(item.kind == Json::Kind::Other && item.scalar != "null" ? std::strtod(item.scalar.c_str(), nullptr)
                                                                          : std::numeric_limits<double>::quiet_NaN());
  return values;
}

inline std::vector<std::string> texts(const Json* list) {
  std::vector<std::string> values;
  if (list) for (const auto& item : list->array) values.push_back(item.scalar);
  return values;
}

inline std::string text(const Json& at, std::string_view key) {
  const auto* found = at.get(key);
  return found ? found->scalar : std::string{};
}

inline std::optional<pluss::pl::Range1d> limits(const Json& at, std::string_view key) {
  const auto* found = at.get(key);
  if (!found || found->array.size() != 2) return std::nullopt;
  const auto both = numbers(found);
  return pluss::pl::Range1d{both[0], both[1]};
}

inline NumberFormat read_format(const Json& format) {
  NumberFormat out;
  out.style = text(format, "style");
  out.decimals = std::atoi(text(format, "decimals").c_str());
  out.grouping = text(format, "grouping") != "false";
  out.negative_parentheses = text(format, "negativeParentheses") == "true";
  out.currency = text(format, "currency");
  out.scale = text(format, "scale");
  out.show_unit = text(format, "showUnit") != "false";
  return out;
}

}  // namespace detail


// The request is one JSON object: kind, colour, group, measure, z, settings, labels, depth, x, y, third, compare, low, high, fixedX,
// fixedY, fixedZ, lines (a list of {name, values}) and format. The answer is the SVG, or a first character of 0x01 followed by the reason the plot cannot be drawn.
inline std::string draw_request(const std::string& request) {
  using namespace detail;
  try {
    const auto parsed = JsonReader(request).parse();
    if (!parsed || parsed->kind != Json::Kind::Object) throw pluss::Error("The plot request is not a JSON object");
    const auto& at = *parsed;
    picture::PlotInput input;
    input.kind = text(at, "kind");
    input.colour = text(at, "colour");
    input.group = text(at, "group");
    input.measure = text(at, "measure");
    input.z = text(at, "z");
    if (const auto* settings = at.get("settings"))
      for (const auto& [key, value] : settings->object) input.settings[key] = value.scalar;
    input.labels = texts(at.get("labels"));
    input.depth = texts(at.get("depth"));
    input.x = numbers(at.get("x"));
    input.y = numbers(at.get("y"));
    input.third = numbers(at.get("third"));
    input.compare = numbers(at.get("compare"));
    // More lines over the same categories: a list of {name, values}.
    if (const auto* lines = at.get("lines"))
      for (const auto& line : lines->array) input.lines.emplace_back(text(line, "name"), numbers(line.get("values")));
    input.low = numbers(at.get("low"));
    input.high = numbers(at.get("high"));
    input.fixed_x = limits(at, "fixedX");
    input.fixed_y = limits(at, "fixedY");
    input.fixed_z = limits(at, "fixedZ");
    if (const auto* format = at.get("format")) input.format = read_format(*format);
    return picture::draw_picture(input);
  } catch (const pluss::Error& error) {
    return "\x01" + error.message();
  } catch (const std::exception& error) {
    return std::string("\x01") + error.what();
  }
}


// One card as the browser sends it: JSON in, the SVG the editor would draw out. A card is the headline number of a plot of one
// number, so a shared page that recomputes the number for the reader's choices draws the card with the editor's own code. The
// request holds value, target (absent for none), better ("higher" or "lower"), background, reference, gauge, gaugeMin, gaugeMax,
// text, ink, unit, label, icon, left, benchmark, trend (a list of numbers) and format. A first character of 0x01 marks a failure.
inline std::string draw_card_request(const std::string& request) {
  using namespace detail;
  try {
    const auto parsed = JsonReader(request).parse();
    if (!parsed || parsed->kind != Json::Kind::Object) throw pluss::Error("The card request is not a JSON object");
    const auto& at = *parsed;
    const auto number = [&](std::string_view key) { return std::strtod(text(at, key).c_str(), nullptr); };
    NumberFormat format;
    if (const auto* given = at.get("format")) format = read_format(*given);
    kpi::Card card;
    card.value = number("value");
    if (const auto* target = at.get("target"); target && target->scalar != "null" && !target->scalar.empty()) card.target = std::strtod(target->scalar.c_str(), nullptr);
    card.better = text(at, "better") == "lower" ? kpi::Better::Lower : kpi::Better::Higher;
    card.format = &format;
    const auto background = text(at, "background");
    if (!background.empty()) card.background = background;
    card.reference = text(at, "reference");
    card.gauge = text(at, "gauge") == "true";
    card.gauge_min = number("gaugeMin");
    card.gauge_max = number("gaugeMax");
    card.text = text(at, "text");
    card.ink = text(at, "ink");
    card.unit = text(at, "unit");
    card.prefix = text(at, "prefix");
    card.label = text(at, "label");
    card.label_size = number("nameSize") / 100;
    card.icon = text(at, "icon");
    card.left = text(at, "left") == "true";
    card.benchmark = text(at, "benchmark");
    card.trend = numbers(at.get("trend"));
    card.bars = text(at, "trendBars") == "true";
    if (const auto aspect = number("aspect"); aspect > 0) card.height = EditorPolicy::report_width / aspect;
    return kpi::svg(card);
  } catch (const pluss::Error& error) {
    return "\x01" + error.message();
  } catch (const std::exception& error) {
    return std::string("\x01") + error.what();
  }
}

}  // namespace pluss::bi::editor::engine
