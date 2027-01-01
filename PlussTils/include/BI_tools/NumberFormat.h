#pragma once

#include <CodeM/core/Errors.h>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

namespace pluss::bi::editor {

// How far a value is scaled down for display, and the letter that says so. One table serves the checks, the text and the
// editor's own picker.
struct NumberScale { std::string_view name; double divisor; std::string_view suffix; };
inline constexpr NumberScale number_scales[] = {{"none", 1.0, ""}, {"thousands", 1e3, "K"}, {"millions", 1e6, "M"}, {"billions", 1e9, "B"}};

inline const NumberScale* find_number_scale(std::string_view name) {
  for (const auto& scale : number_scales) if (scale.name == name) return &scale;
  return nullptr;
}

// Reads the whole text as one finite number. strtod does the reading because floating-point from_chars is missing from
// the C++ library of some systems; text that is empty, starts with a space or has anything after the number is refused.
inline bool parse_number(std::string_view text, double& value) {
  if (text.empty() || std::isspace(static_cast<unsigned char>(text.front()))) return false;
  const std::string owned(text);
  char* end = nullptr;
  value = std::strtod(owned.c_str(), &end);
  return end == owned.c_str() + owned.size() && std::isfinite(value);
}

struct NumberFormat {
  std::string style = "general";
  int decimals = 2;
  bool grouping = true;
  bool negative_parentheses = false;
  std::string currency = "CAD";
  std::string scale = "none";   // see number_scales; a percent is never scaled
  bool show_unit = true;        // write the letter of the scale (K, M, B) after a scaled number
};

inline constexpr int max_format_decimals = 12;

inline void validate_number_format(const NumberFormat& format) {
  if (format.style != "general" && format.style != "decimal" &&
      format.style != "percent" && format.style != "currency")
    throw pluss::Error("Choose General, Decimal, Percent, or Currency");
  if (format.decimals < 0 || format.decimals > max_format_decimals)
    throw pluss::Error("Decimal places must be between 0 and " +
                       std::to_string(max_format_decimals));
 if (!find_number_scale(format.scale)) throw pluss::Error("Choose none, thousands, millions or billions as the scale");
  if (format.currency != "CAD" && format.currency != "USD" &&
      format.currency != "EUR" && format.currency != "GBP")
    throw pluss::Error("Choose CAD, USD, EUR, or GBP as the currency");
}

// True when the format leaves a number as it is (General, no scale), so its short reading text is all that is shown.
inline bool format_is_general(const NumberFormat& format) {
  return format.style == "general" && find_number_scale(format.scale)->divisor == 1.0;
}

inline std::string format_number_text(std::string_view raw, const NumberFormat& format) {
  const auto* scale = format.style == "percent" ? &number_scales[0] : find_number_scale(format.scale);
  if (format.style == "general" && scale->divisor == 1.0) return std::string(raw);
  double value = 0.0;
  try {
    std::size_t used = 0;
    value = std::stod(std::string(raw), &used);
    if (used != raw.size() || !std::isfinite(value)) return std::string(raw);
  } catch (const std::exception&) { return std::string(raw); }
  if (format.style == "percent") value *= 100.0;
  else value /= scale->divisor;
  const bool negative = std::signbit(value) && value != 0.0;
  std::ostringstream stream;
  stream << std::fixed << std::setprecision(format.decimals) << std::abs(value);
  std::string number = stream.str();
  if (format.grouping) {
    const auto dot = number.find('.');
    const auto end = dot == std::string::npos ? number.size() : dot;
    for (std::size_t at = end; at > 3; at -= 3) number.insert(at - 3, ",");
  }
  if (format.style == "currency") {
    const std::string symbol = format.currency == "EUR" ? "€" :
                               format.currency == "GBP" ? "£" :
                               format.currency == "USD" ? "US$" : "CA$";
    number.insert(0, symbol);
  }
  if (format.style == "percent") number += '%';
  else if (format.show_unit) number += scale->suffix;
  if (negative) return format.negative_parentheses ? '(' + number + ')' : '-' + number;
  return number;
}

} // namespace pluss::bi::editor
