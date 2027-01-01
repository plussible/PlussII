#include <BI_tools/ErrorText.h>
#include <BI_tools/Formula.h>
#include <BI_tools/EditorPolicy.h>
#include <pluss/bi/detail/json_lite.h>
#include <span>

#include <pluss/codem/series_factory.h>
#include <pluss/coden/note_factory.h>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace pluss::bi::editor {
namespace {

using Shelf = pluss::table::Shelf;
using Frame = pluss::table::DataFrame;
using Kind = pluss::table::ShelfKind;

[[noreturn]] void fail(std::size_t position, std::string_view message) {
  throw pluss::Error("Formula at character " + std::to_string(position + 1) + ": " + std::string(message));
}

std::string upper(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
    return static_cast<char>(std::toupper(c));
  });
  return text;
}

bool numeric(const FormulaValue& value) {
  return std::holds_alternative<double>(value) ||
         (std::holds_alternative<Shelf>(value) && std::get<Shelf>(value).kind() == Kind::Series);
}

bool column(const FormulaValue& value) { return std::holds_alternative<Shelf>(value); }

bool boolean_column(const FormulaValue& value) {
  const auto* shelf = std::get_if<Shelf>(&value);
  return shelf && shelf->kind() == Kind::Series &&
         shelf->as_series().scalar_type() == pluss::ScalarType::Bool;
}

Shelf as_column(const FormulaValue& value, std::int64_t size) {
  if (const auto* shelf = std::get_if<Shelf>(&value)) return *shelf;
  if (const auto* number = std::get_if<double>(&value))
    return Shelf(pluss::series::full({size}, *number, pluss::ScalarType::Float64));
  return Shelf(pluss::note::full({size}, std::get<std::string>(value)));
}

std::int64_t column_size(const FormulaValue& left, const FormulaValue& right) {
  if (const auto* shelf = std::get_if<Shelf>(&left)) return shelf->size();
  return std::get<Shelf>(right).size();
}

double number(const FormulaValue& value, std::size_t position) {
  if (const auto* result = std::get_if<double>(&value)) return *result;
  fail(position, "expected a number");
}

std::int64_t row_index(const FormulaValue& value, std::int64_t size, std::size_t position) {
  const auto selected = number(value, position);
  if (!std::isfinite(selected) || selected != std::floor(selected) || selected < 1.0 ||
      selected > static_cast<double>(size))
    fail(position, "row position must be a whole number from 1 to " + std::to_string(size));
  return static_cast<std::int64_t>(selected) - 1;
}

bool truth(const FormulaValue& value, std::size_t position) {
  return number(value, position) != 0.0;
}

FormulaValue binary(std::string_view op, FormulaValue left, FormulaValue right, std::size_t position) {
  if (std::holds_alternative<Frame>(left) || std::holds_alternative<Frame>(right)) {
    try {
      if (const auto* frame = std::get_if<Frame>(&left)) {
        if (const auto* value = std::get_if<double>(&right)) {
          if (op == "+") return *frame + *value;
          if (op == "-") return *frame - *value;
          if (op == "*") return *frame * *value;
          if (op == "/") return *frame / *value;
        }
        if (const auto* other = std::get_if<Frame>(&right)) {
          if (op == "+") return *frame + *other;
          if (op == "-") return *frame - *other;
          if (op == "*") return *frame * *other;
          if (op == "/") return *frame / *other;
        }
      }
      if (const auto* frame = std::get_if<Frame>(&right)) {
        if (const auto* value = std::get_if<double>(&left)) {
          if (op == "+") return *value + *frame;
          if (op == "-") return *value - *frame;
          if (op == "*") return *value * *frame;
          if (op == "/") return *value / *frame;
        }
      }
    } catch (const std::exception& error) { fail(position, error_text(error)); }
    fail(position, "operator is not supported for this table-shaped range");
  }
  const bool logic = op == "AND" || op == "OR";
  const bool comparison = op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=";
  if (logic && (!numeric(left) || !numeric(right))) fail(position, "logical operands must be numeric or Boolean");
  if (!logic && !comparison && (!numeric(left) || !numeric(right)))
    fail(position, "arithmetic operands must be numeric");
  if (comparison && numeric(left) != numeric(right)) fail(position, "cannot compare text and numbers");
  if (!column(left) && !column(right)) {
    if (comparison && std::holds_alternative<std::string>(left)) {
      const auto& a = std::get<std::string>(left);
      const auto& b = std::get<std::string>(right);
      if (op == "==") return a == b ? 1.0 : 0.0;
      if (op == "!=") return a != b ? 1.0 : 0.0;
      if (op == "<") return a < b ? 1.0 : 0.0;
      if (op == "<=") return a <= b ? 1.0 : 0.0;
      if (op == ">") return a > b ? 1.0 : 0.0;
      return a >= b ? 1.0 : 0.0;
    }
    const auto a = number(left, position);
    const auto b = number(right, position);
    if (op == "+") return a + b;
    if (op == "-") return a - b;
    if (op == "*") return a * b;
    if (op == "/") {
      if (b == 0.0) fail(position, "division by zero");
      return a / b;
    }
    if (op == "==") return a == b ? 1.0 : 0.0;
    if (op == "!=") return a != b ? 1.0 : 0.0;
    if (op == "<") return a < b ? 1.0 : 0.0;
    if (op == "<=") return a <= b ? 1.0 : 0.0;
    if (op == ">") return a > b ? 1.0 : 0.0;
    if (op == ">=") return a >= b ? 1.0 : 0.0;
    if (op == "AND") return (a != 0.0 && b != 0.0) ? 1.0 : 0.0;
    if (op == "OR") return (a != 0.0 || b != 0.0) ? 1.0 : 0.0;
  }
  const auto size = column_size(left, right);
  auto a = as_column(left, size);
  auto b = as_column(right, size);
  try {
    if (boolean_column(left) && boolean_column(right)) {
      if (op == "+") return a | b;
      if (op == "*") return a & b;
    }
    if (op == "+") return a + b;
    if (op == "-") return a - b;
    if (op == "*") return a * b;
    if (op == "/") return a / b;
    if (op == "==") return a == b;
    if (op == "!=") return a != b;
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    if (op == ">=") return a >= b;
    if (op == "AND") return a & b;
    if (op == "OR") return a | b;
  } catch (const std::exception& error) { fail(position, error_text(error)); }
  fail(position, "unknown operator");
}

using Arguments = std::span<const FormulaValue>;
struct Function {
  std::string_view name, category;
  std::vector<std::string_view> parameters;
  // Control forms capture their argument expressions before evaluation.
  FormulaValue (*run)(Arguments, std::size_t) = nullptr;
  bool variadic = false;
};

const Shelf& require_column(const FormulaValue& value, std::optional<Kind> kind = {}) {
  const auto* values = std::get_if<Shelf>(&value);
  if (!values) throw pluss::Error("expected a column");
  if (kind && values->kind() != *kind)
    throw pluss::Error(*kind == Kind::Series ? "expected a numeric column" : *kind == Kind::Timeline ? "expected a date column" : "expected a text column");
  return *values;
}

template<auto Transform>
FormulaValue numeric_column(Arguments args, std::size_t) {
  return Transform(require_column(args.front(), Kind::Series));
}

// A part of each date of a date column, as the Date part step reads it.
template<auto Part>
FormulaValue date_part(Arguments args, std::size_t) {
  return Part(require_column(args.front(), Kind::Timeline).tl());
}

template<auto Transform>
FormulaValue text_transform(Arguments args, std::size_t) {
  const auto& input = args.front();
  if (std::holds_alternative<std::string>(input)) {
    const auto result = Transform(as_column(input, 1));
    if (result.kind() == Kind::Series) return result.value().to_dbl();
    return result.value().to_str();
  }
  return Transform(require_column(input, Kind::Note));
}

template<auto Transform>
FormulaValue periods(Arguments args, std::size_t position) {
  const auto& values = require_column(args.front(), Kind::Series);
  const auto n = number(args[1], position);
  if (!std::isfinite(n) || n < 1 || n != std::floor(n) || n > values.size())
    fail(position, "periods must be a positive whole number within the selected column");
  return Transform(values.ts(), static_cast<std::int64_t>(n));
}

template<auto Transform>
FormulaValue paired(Arguments args, std::size_t position) {
  const auto& left = require_column(args[0], Kind::Series);
  const auto& right = require_column(args[1], Kind::Series);
  if (left.size() != right.size()) fail(position, "column lengths differ");
  return Transform(left, right);
}

FormulaValue clip_call(Arguments args, std::size_t position) {
  if (!numeric(args[0])) fail(position, "CLIP requires a numeric value or column");
  const auto lower = number(args[1], position);
  const auto upper = number(args[2], position);
  if (lower > upper) fail(position, "CLIP minimum exceeds maximum");
  if (const auto* value = std::get_if<double>(&args[0])) return std::clamp(*value, lower, upper);
  return std::get<Shelf>(args[0]).clip(lower, upper);
}

FormulaValue coalesce_call(Arguments args, std::size_t position) {
  if (!column(args[0])) return args[0];
  const auto& first = std::get<Shelf>(args[0]);
  if (numeric(args[0]) != numeric(args[1])) fail(position, "COALESCE values must have compatible types");
  return Shelf::select({first.notnull()}, {first}, as_column(args[1], first.size()));
}

FormulaValue pick_call(Arguments args, std::size_t position) {
  if (args.size() < 2) fail(position, "PICK needs a column and at least one row position");
  const auto* values = std::get_if<Shelf>(&args[0]);
  if (!values) fail(position, "PICK first argument must be a column");
  if (args.size() - 1 > EditorPolicy::max_selection_cells)
    fail(position, "PICK has too many row positions");
  std::vector<std::int64_t> positions;
  positions.reserve(args.size() - 1);
  for (std::size_t i = 1; i < args.size(); ++i)
    positions.push_back(row_index(args[i], values->size(), position));
  return values->take(positions);
}

FormulaValue filter_call(Arguments args, std::size_t position) {
  const auto* mask = std::get_if<Shelf>(&args[1]);
  if (!mask || mask->kind() != Kind::Series)
    fail(position, "FILTER needs a numeric or Boolean condition column");
  if (const auto* frame = std::get_if<Frame>(&args[0])) {
    if (frame->ncases() != mask->size())
      fail(position, "FILTER range and condition lengths differ");
    return frame->filter(*mask);
  }
  const auto* values = std::get_if<Shelf>(&args[0]);
  if (!values) fail(position, "FILTER first argument must be a column or table-shaped range");
  if (values->size() != mask->size())
    fail(position, "FILTER column and condition lengths differ");
  return values->filter(*mask);
}

FormulaValue column_call(Arguments args, std::size_t position) {
  const auto* frame = std::get_if<Frame>(&args[0]);
  const auto* feature = std::get_if<std::string>(&args[1]);
  if (!frame || !feature) fail(position, "COLUMN needs a table-shaped range and a column name");
  const auto features = frame->features();
  if (std::find(features.begin(), features.end(), *feature) == features.end())
    fail(position, "unknown column '" + *feature + "'");
  return frame->features(*feature);
}

// Two texts side by side, row by row; a text value is repeated for every row. Nest the call for more parts.
FormulaValue concat_call(Arguments args, std::size_t position) {
  const auto* left = std::get_if<Shelf>(&args[0]);
  const auto* right = std::get_if<Shelf>(&args[1]);
  if (!left && !right) return std::get<std::string>(args[0]) + std::get<std::string>(args[1]);
  const auto rows = left ? left->size() : right->size();
  const auto part = [&](const FormulaValue& value) {
    if (const auto* column = std::get_if<Shelf>(&value)) {
      if (column->kind() != Kind::Note) fail(position, "CONCAT joins text; convert numbers to text first");
      return *column;
    }
    if (!std::holds_alternative<std::string>(value)) fail(position, "CONCAT joins text columns and text values");
    return as_column(value, rows);
  };
  const auto first = part(args[0]), second = part(args[1]);
  if (first.size() != second.size()) fail(position, "CONCAT columns have different lengths");
  return first.add(second);
}


// One number or one value per row: the same function of a value, or of every row of a column.
template<auto Scalar, auto Column>
FormulaValue math_call(Arguments args, std::size_t position) {
  if (!numeric(args[0])) fail(position, "this function requires a numeric value or column");
  if (const auto* n = std::get_if<double>(&args[0])) return Scalar(*n);
  return Column(require_column(args[0], Kind::Series));
}

// A value or a column against a value or a column, row by row.
template<auto Scalar, auto ColumnColumn, auto ColumnNumber, auto NumberColumn>
FormulaValue math_pair_call(Arguments args, std::size_t position) {
  if (!numeric(args[0]) || !numeric(args[1])) fail(position, "this function requires numeric values or columns");
  const auto* x = std::get_if<double>(&args[0]);
  const auto* y = std::get_if<double>(&args[1]);
  if (x && y) return Scalar(*x, *y);
  if (!x && y) return ColumnNumber(require_column(args[0], Kind::Series), *y);
  if (x && !y) return NumberColumn(*x, require_column(args[1], Kind::Series));
  const auto& a = require_column(args[0], Kind::Series);
  const auto& b = require_column(args[1], Kind::Series);
  if (a.size() != b.size()) fail(position, "column lengths differ");
  return ColumnColumn(a, b);
}

// The p-th percentile, p between 0 and 100, of a column.
FormulaValue percentile_call(Arguments args, std::size_t position) {
  const auto& values = require_column(args[0], Kind::Series);
  const auto p = number(args[1], position);
  if (!std::isfinite(p) || p < 0 || p > 100) fail(position, "the percentile must lie between 0 and 100");
  return values.percentiles({p / 100.0}).slice(0, 1).value().to_dbl();
}

constexpr double pi = 3.14159265358979323846;

// Signatures are shared by dispatch and the sidebar. Only the parser's
// lazy forms and variadic PICK have non-fixed argument lists.
constexpr auto average = numeric_column<[](const Shelf& v) { return v.mean().to_dbl(); }>;
const Function functions[] = {
  {"SUM", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.sum().to_dbl(); }>},
  {"PRODUCT", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.prod().to_dbl(); }>},
  {"AVG", "Statistics", {"numbers"}, average},
  {"AVERAGE", "Statistics", {"numbers"}, average},
  {"MEAN", "Statistics", {"numbers"}, average},
  {"MEDIAN", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.median().to_dbl(); }>},
  {"MIN", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.min().to_dbl(); }>},
  {"MAX", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.max().to_dbl(); }>},
  {"VAR", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.var().to_dbl(); }>},
  {"VARP", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.var(false).to_dbl(); }>},
  {"STDEV", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.std().to_dbl(); }>},
  {"STDEVP", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.std(false).to_dbl(); }>},
  {"SKEW", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.skew().to_dbl(); }>},
  {"KURT", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.kurtosis().to_dbl(); }>},
  {"COUNT", "Statistics", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return static_cast<double>(require_column(a[0]).count().to_int()); }},
  {"CORR", "Statistics", {"x", "y"}, paired<[](const Shelf& x, const Shelf& y) { return x.corr(y); }>},
  {"COVAR", "Statistics", {"x", "y"}, paired<[](const Shelf& x, const Shelf& y) { return x.covar(y).to_dbl(); }>},
  {"ABS", "Math", {"value"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* n = std::get_if<double>(&a[0])) return std::abs(*n);
    return require_column(a[0], Kind::Series).abs();
  }},
  {"LOG", "Math", {"value"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* n = std::get_if<double>(&a[0])) return std::log(*n);
    return require_column(a[0], Kind::Series).log();
  }},
  {"EXP", "Math", {"value"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* n = std::get_if<double>(&a[0])) return std::exp(*n);
    return require_column(a[0], Kind::Series).exp();
  }},
  {"ROUND", "Math", {"value"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* n = std::get_if<double>(&a[0])) return std::round(*n);
    return require_column(a[0], Kind::Series).round();
  }},
  {"CLIP", "Math", {"value", "lower", "upper"}, clip_call},
  {"SQRT", "Math", {"value"}, math_call<[](double x) { return std::sqrt(x); }, [](const Shelf& v) { return v.sqrt(); }>},
  {"SQUARE", "Math", {"value"}, math_call<[](double x) { return x * x; }, [](const Shelf& v) { return v.mul(v); }>},
  {"SIN", "Math", {"value"}, math_call<[](double x) { return std::sin(x); }, [](const Shelf& v) { return v.sin(); }>},
  {"COS", "Math", {"value"}, math_call<[](double x) { return std::cos(x); }, [](const Shelf& v) { return v.cos(); }>},
  {"TAN", "Math", {"value"}, math_call<[](double x) { return std::tan(x); }, [](const Shelf& v) { return v.tan(); }>},
  {"ASIN", "Math", {"value"}, math_call<[](double x) { return std::asin(x); }, [](const Shelf& v) { return v.asin(); }>},
  {"ACOS", "Math", {"value"}, math_call<[](double x) { return std::acos(x); }, [](const Shelf& v) { return v.acos(); }>},
  {"ATAN", "Math", {"value"}, math_call<[](double x) { return std::atan(x); }, [](const Shelf& v) { return v.atan(); }>},
  {"SINH", "Math", {"value"}, math_call<[](double x) { return std::sinh(x); }, [](const Shelf& v) { return v.sinh(); }>},
  {"COSH", "Math", {"value"}, math_call<[](double x) { return std::cosh(x); }, [](const Shelf& v) { return v.cosh(); }>},
  {"TANH", "Math", {"value"}, math_call<[](double x) { return std::tanh(x); }, [](const Shelf& v) { return v.tanh(); }>},
  {"DEGREES", "Math", {"value"}, math_call<[](double x) { return x * 180.0 / pi; }, [](const Shelf& v) { return v.mul(180.0 / pi); }>},
  {"RADIANS", "Math", {"value"}, math_call<[](double x) { return x * pi / 180.0; }, [](const Shelf& v) { return v.mul(pi / 180.0); }>},
  {"FLOOR", "Math", {"value"}, math_call<[](double x) { return std::floor(x); }, [](const Shelf& v) { return v.floor(); }>},
  {"CEIL", "Math", {"value"}, math_call<[](double x) { return std::ceil(x); }, [](const Shelf& v) { return v.ceil(); }>},
  {"TRUNC", "Math", {"value"}, math_call<[](double x) { return std::trunc(x); }, [](const Shelf& v) { return v.trunc(); }>},
  {"SIGN", "Math", {"value"}, math_call<[](double x) { return (x > 0.0) - (x < 0.0) + 0.0; }, [](const Shelf& v) { return v.sign(); }>},
  {"LOG10", "Math", {"value"}, math_call<[](double x) { return std::log10(x); }, [](const Shelf& v) { return v.log10(); }>},
  {"LOG2", "Math", {"value"}, math_call<[](double x) { return std::log2(x); }, [](const Shelf& v) { return v.log2(); }>},
  {"LOG1P", "Math", {"value"}, math_call<[](double x) { return std::log1p(x); }, [](const Shelf& v) { return v.log1p(); }>},
  {"EXPM1", "Math", {"value"}, math_call<[](double x) { return std::expm1(x); }, [](const Shelf& v) { return v.expm1(); }>},
  {"ASINH", "Math", {"value"}, math_call<[](double x) { return std::asinh(x); }, [](const Shelf& v) { return v.asinh(); }>},
  {"ACOSH", "Math", {"value"}, math_call<[](double x) { return std::acosh(x); }, [](const Shelf& v) { return v.acosh(); }>},
  {"ATANH", "Math", {"value"}, math_call<[](double x) { return std::atanh(x); }, [](const Shelf& v) { return v.atanh(); }>},
  {"RECIP", "Math", {"value"}, math_call<[](double x) { return 1.0 / x; }, [](const Shelf& v) { return v.reciprocal(); }>},
  {"ERF", "Math", {"value"}, math_call<[](double x) { return std::erf(x); }, [](const Shelf& v) { return v.erf(); }>},
  {"ERFC", "Math", {"value"}, math_call<[](double x) { return std::erfc(x); }, [](const Shelf& v) { return v.erfc(); }>},
  {"LGAMMA", "Math", {"value"}, math_call<[](double x) { return std::lgamma(x); }, [](const Shelf& v) { return v.lgamma(); }>},
  {"SIGMOID", "Math", {"value"}, math_call<[](double x) { return 1.0 / (1.0 + std::exp(-x)); }, [](const Shelf& v) { return v.sigmoid(); }>},
  {"LOGIT", "Math", {"value"}, math_call<[](double x) { return std::log(x / (1.0 - x)); }, [](const Shelf& v) { return v.logit(); }>},
  {"CBRT", "Math", {"value"}, math_call<[](double x) { return std::cbrt(x); }, [](const Shelf& v) { return v.cbrt(); }>},
  {"EXP2", "Math", {"value"}, math_call<[](double x) { return std::exp2(x); }, [](const Shelf& v) { return v.exp2(); }>},
  {"FRAC", "Math", {"value"}, math_call<[](double x) { return x - std::trunc(x); }, [](const Shelf& v) { return v.frac(); }>},
  {"LN", "Math", {"value"}, math_call<[](double x) { return std::log(x); }, [](const Shelf& v) { return v.log(); }>},
  {"HYPOT", "Math", {"x", "y"}, math_pair_call<
      [](double a, double b) { return std::hypot(a, b); },
      [](const Shelf& a, const Shelf& b) { return a.mul(a).add(b.mul(b)).sqrt(); },
      [](const Shelf& a, double b) { return a.mul(a).add(b * b).sqrt(); },
      [](double a, const Shelf& b) { return b.mul(b).add(a * a).sqrt(); }>},
  {"POW", "Math", {"base", "exponent"}, math_pair_call<
      [](double a, double b) { return std::pow(a, b); },
      [](const Shelf& a, const Shelf& b) { return a.pow(b); },
      [](const Shelf& a, double b) { return a.pow(b); },
      [](double a, const Shelf& b) { return b.rpow(a); }>},
  {"MOD", "Math", {"value", "divisor"}, math_pair_call<
      [](double a, double b) { return b == 0.0 ? std::nan("") : a - b * std::floor(a / b); },
      [](const Shelf& a, const Shelf& b) { return a.mod(b); },
      [](const Shelf& a, double b) { return a.mod(b); },
      [](double a, const Shelf& b) { return b.rmod(a); }>},
  {"MAD", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.mad().to_dbl(); }>},
  {"SE", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.se().to_dbl(); }>},
  {"RANGE", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.max().to_dbl() - v.min().to_dbl(); }>},
  {"SUMSQ", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.mul(v).sum().to_dbl(); }>},
  {"RMS", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return std::sqrt(v.mul(v).mean().to_dbl()); }>},
  {"CV", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.std().to_dbl() / v.mean().to_dbl(); }>},
  {"GEOMEAN", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return std::exp(v.log().mean().to_dbl()); }>},
  {"HARMEAN", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return static_cast<double>(v.count().to_int()) / v.rdiv(1.0).sum().to_dbl(); }>},
  {"MODE", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.mode().slice(0, 1).value().to_dbl(); }>},
  {"NDISTINCT", "Statistics", {"column"}, numeric_column<[](const Shelf& v) { return static_cast<double>(v.ndistinct().to_int()); }>},
  {"PERCENTILE", "Statistics", {"numbers", "percent"}, percentile_call},
  {"IQR", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { const auto q = v.percentiles({0.25, 0.75}); return q.slice(1, 2).value().to_dbl() - q.slice(0, 1).value().to_dbl(); }>},
  {"ZSCORE", "Statistics", {"numbers"}, numeric_column<[](const Shelf& v) { return v.sub(v.mean().to_dbl()).div(v.std().to_dbl()); }>},
  {"SPEARMAN", "Statistics", {"x", "y"}, paired<[](const Shelf& x, const Shelf& y) { return x.corr(y, pluss::table::ShelfCorrMethod::Spearman); }>},
  {"KENDALL", "Statistics", {"x", "y"}, paired<[](const Shelf& x, const Shelf& y) { return x.corr(y, pluss::table::ShelfCorrMethod::KendallTau); }>},
  {"TRIM", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.strip(); }>},
  {"LTRIM", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.lstrip(); }>},
  {"RTRIM", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.rstrip(); }>},
  {"UPPER", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.upper(); }>},
  {"LOWER", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.lower(); }>},
  {"PROPER", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.titlecase(); }>},
  {"LEN", "Text", {"text"}, text_transform<[](const Shelf& v) { return v.length(); }>},
  {"CONCAT", "Text", {"first", "second"}, concat_call},
  {"YEAR", "Dates", {"dates"}, date_part<[](const pluss::table::ShelfTimelineAccessor& t) { return t.year(); }>},
  {"QUARTER", "Dates", {"dates"}, date_part<[](const pluss::table::ShelfTimelineAccessor& t) { return t.quarter(); }>},
  {"MONTH", "Dates", {"dates"}, date_part<[](const pluss::table::ShelfTimelineAccessor& t) { return t.month(); }>},
  {"DAY", "Dates", {"dates"}, date_part<[](const pluss::table::ShelfTimelineAccessor& t) { return t.day(); }>},
  {"WEEKDAY", "Dates", {"dates"}, date_part<[](const pluss::table::ShelfTimelineAccessor& t) { return (t.weekday() + 1.0).mod(7.0) + 1.0; }>},   // Sunday is 1 through Saturday is 7
  {"ISNULL", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).isnull(); }},
  {"NOTNULL", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).notnull(); }},
  {"ISNAN", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).isnan(); }},
  {"ISINF", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).isinf(); }},
  {"ISFINITE", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).isfinite(); }},
  {"COALESCE", "Missing values", {"column", "fallback"}, coalesce_call},
  {"FFILL", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).ffill(); }},
  {"BFILL", "Missing values", {"column"}, [](Arguments a, std::size_t) -> FormulaValue { return require_column(a[0]).bfill(); }},
  {"INTERPOLATE", "Missing values", {"numbers"}, numeric_column<[](const Shelf& v) { return v.interp(); }>},
  {"CUMSUM", "Time series", {"numbers"}, numeric_column<[](const Shelf& v) { return v.cumsum(); }>},
  {"CUMMIN", "Time series", {"numbers"}, numeric_column<[](const Shelf& v) { return v.cummin(); }>},
  {"CUMMAX", "Time series", {"numbers"}, numeric_column<[](const Shelf& v) { return v.cummax(); }>},
  {"CUMPROD", "Time series", {"numbers"}, numeric_column<[](const Shelf& v) { return v.cumprod(); }>},
  {"LAG", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.lag(n); }>},
  {"LEAD", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.lead(n); }>},
  {"DIFF", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.diff(n); }>},
  {"MOVAVG", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.rolling(n); }>},
  {"RETURNS", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.returns(n); }>},
  {"LOGRETURNS", "Time series", {"numbers", "periods"}, periods<[](const auto& ts, auto n) { return ts.log_returns(n); }>},
  {"RANK", "Ranking", {"numbers"}, numeric_column<[](const Shelf& v) { return v.rank(); }>},
  {"DENSERANK", "Ranking", {"numbers"}, numeric_column<[](const Shelf& v) { return v.rank(pluss::table::RankTieRule::Dense); }>},
  {"ROWS", "Ranges", {"range"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* table = std::get_if<Frame>(&a[0])) return static_cast<double>(table->ncases());
    return static_cast<double>(require_column(a[0]).size());
  }},
  {"COLUMNS", "Ranges", {"range"}, [](Arguments a, std::size_t) -> FormulaValue {
    if (const auto* table = std::get_if<Frame>(&a[0])) return static_cast<double>(table->nfeatures());
    require_column(a[0]);
    return 1.0;
  }},
  {"COLUMN", "Ranges", {"table", "name"}, column_call},
  {"PICK", "Ranges", {"column", "row", "..."}, pick_call, true},
  {"FILTER", "Ranges", {"range", "condition"}, filter_call},
  {"IF", "Logic", {"condition", "yes", "[no]"}},
  {"SWITCH", "Logic", {"value", "case", "result", "...", "[default]"}},
  {"LET", "Logic", {"name", "value", "[result]"}},
  {"FOR", "Logic", {"collection", "body", "empty"}},
};

const Function& lookup_function(std::string_view name, std::size_t position) {
  for (const auto& fn : functions) if (fn.name == name) return fn;
  fail(position, "unknown function " + std::string(name));
}

FormulaValue call(const Function& fn, Arguments args, std::size_t position) {
  if (!fn.variadic && args.size() != fn.parameters.size())
    fail(position, std::string(fn.name) + " expects " + std::to_string(fn.parameters.size()) + " argument(s)");
  try {
    return fn.run(args, position);
  } catch (const std::exception& error) {
    if (std::string_view(error_text(error)).starts_with("Formula at character ")) throw;
    fail(position, std::string(fn.name) + ": " + error_text(error));
  }
}

enum class TokenKind { End, Identifier, Number, Text, Symbol };
struct Token { TokenKind kind; std::string text; std::size_t position; };

class Parser {
public:
  Parser(std::string_view source, const pluss::table::DataFrame& frame,
         std::map<std::string, FormulaValue> variables = {}, std::size_t base = 0,
         std::size_t nesting = 0)
      : source_(source), frame_(frame), base_(base), nesting_(nesting),
        variables_(std::move(variables)) {
    if (source.size() > EditorPolicy::max_formula_chars) fail(base_, "formula is too long");
    if (nesting_ >= EditorPolicy::max_formula_depth) fail(base_, "formula is nested too deeply");
    next();
  }

  FormulaValue run() {
    if (token_.text == "=") next();
    FormulaValue result = std::monostate{};
    bool has_result = false;
    while (token_.kind != TokenKind::End) {
      result = expression(1);
      has_result = true;
      if (token_.kind == TokenKind::End) break;
      expect(";");
    }
    if (!has_result) fail(base_, "formula needs a final result expression");
    if (const auto* shelf = std::get_if<Shelf>(&result); shelf && shelf->size() > EditorPolicy::max_extract_rows())
      fail(base_, "result exceeds the row limit");
    if (const auto* frame = std::get_if<Frame>(&result); frame &&
        (frame->ncases() > EditorPolicy::max_extract_rows() || frame->nfeatures() > EditorPolicy::max_extract_columns ||
         (frame->nfeatures() && frame->ncases() > EditorPolicy::max_extract_cells() / frame->nfeatures())))
      fail(base_, "result exceeds the table limit");
    return result;
  }

private:
  struct Argument { std::size_t start; std::size_t length; };

  std::vector<Argument> capture_arguments(std::size_t open) {
    std::vector<Argument> args;
    std::size_t start = open + 1;
    int parentheses = 0;
    int brackets = 0;
    char quote = 0;
    bool escape = false;
    for (std::size_t i = start; i < source_.size(); ++i) {
      const char c = source_[i];
      if (quote) {
        if (escape) escape = false;
        else if (c == '\\') escape = true;
        else if (c == quote) quote = 0;
        continue;
      }
      if (c == '"' || c == '\'') { quote = c; continue; }
      if (c == '[') { ++brackets; continue; }
      if (c == ']') { --brackets; continue; }
      if (c == '(') { ++parentheses; continue; }
      if (c == ')' && parentheses) { --parentheses; continue; }
      if (c == ',' && !parentheses && !brackets) {
        args.push_back({start, i - start});
        start = i + 1;
        continue;
      }
      if (c == ')' && !brackets) {
        if (i > start || !args.empty()) args.push_back({start, i - start});
        cursor_ = i + 1;
        next();
        return args;
      }
    }
    fail(base_ + open, "unclosed function call");
  }

  FormulaValue evaluate_argument(const Argument& arg,
                                 std::map<std::string, FormulaValue> variables) const {
    return Parser(source_.substr(arg.start, arg.length), frame_,
                  std::move(variables), base_ + arg.start, nesting_ + 1).run();
  }

  FormulaValue special_call(const std::string& name, std::size_t position,
                            std::size_t open) {
    auto args = capture_arguments(open);
    auto eval = [&](std::size_t i) { return evaluate_argument(args.at(i), variables_); };
    auto require = [&](std::size_t minimum, std::size_t maximum) {
      if (args.size() < minimum || args.size() > maximum)
        fail(position, name + " expects " + std::to_string(minimum) +
             (minimum == maximum ? "" : " to " + std::to_string(maximum)) + " argument(s)");
    };
    if (name == "LET") {
      if (args.size() < 2)
        fail(position, "LET needs at least one name/value pair");
      auto variables = variables_;
      const auto bindings = args.size() - args.size() % 2;
      for (std::size_t i = 0; i < bindings; i += 2) {
        auto text = source_.substr(args[i].start, args[i].length);
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos) fail(base_ + args[i].start, "LET needs a variable name");
        const auto last = text.find_last_not_of(" \t\r\n");
        text = text.substr(first, last - first + 1);
        if (text.empty() || !(std::isalpha(static_cast<unsigned char>(text.front())) || text.front() == '_') ||
            !std::all_of(text.begin() + 1, text.end(), [](unsigned char c) { return std::isalnum(c) || c == '_'; }))
          fail(base_ + args[i].start, "LET variable name must be an identifier");
        const auto variable = upper(std::string(text));
        if (variable == "DATA" || variable == "ITEM" || variable == "TRUE" ||
            variable == "FALSE" || variable == "NONE")
          fail(base_ + args[i].start, "LET cannot replace a reserved name");
        variables[variable] = evaluate_argument(args[i + 1], variables);
        if (i + 2 == args.size()) {
          // Shorthand also binds the names for later statements in this formula.
          variables_ = std::move(variables);
          return variables_.at(variable);
        }
      }
      return evaluate_argument(args.back(), std::move(variables));
    }
    if (name == "IF") {
      require(2, 3);
      const auto condition = eval(0);
      if (!numeric(condition)) fail(position, "IF condition must be numeric or Boolean");
      if (!column(condition)) {
        if (truth(condition, position)) return eval(1);
        return args.size() == 3 ? eval(2) : FormulaValue(std::monostate{});
      }
      auto yes = eval(1);
      auto no = args.size() == 3 ? eval(2) : FormulaValue(std::monostate{});
      if (!numeric(yes) && !std::holds_alternative<std::string>(yes) &&
          !std::holds_alternative<Shelf>(yes)) fail(position, "IF branch must be a scalar or column");
      try {
        const auto mask = std::get<Shelf>(condition);
        const auto yes_column = as_column(yes, mask.size());
        if (std::holds_alternative<std::monostate>(no))
          return Shelf::select({mask}, {yes_column}, pluss::null_t{});
        if (numeric(yes) != numeric(no)) fail(position, "IF branches must have compatible types");
        return Shelf::select({mask}, {yes_column}, as_column(no, mask.size()));
      } catch (const pluss::Error& error) {
        if (std::string_view(error_text(error)).starts_with("Formula at character ")) throw;
        fail(position, error_text(error));
      }
    }
    if (name == "FOR") {
      require(2, 3);
      auto collection = eval(0);
      const auto* shelf = std::get_if<Shelf>(&collection);
      const auto* table = std::get_if<Frame>(&collection);
      if (!shelf && !table) fail(position, "FOR collection must be a column or table-shaped range");
      if ((shelf && shelf->size() > EditorPolicy::max_extract_rows()) ||
          (table && table->ncases() > EditorPolicy::max_extract_rows()))
        fail(position, "FOR exceeds the row limit");
      if ((shelf && shelf->size() == 0) || (table && table->ncases() == 0))
        return args.size() == 3 ? eval(2) : FormulaValue(std::monostate{});
      auto variables = variables_;
      variables["ITEM"] = std::move(collection);
      return evaluate_argument(args[1], std::move(variables));
    }
    if (name == "SWITCH") {
      if (args.size() < 3) fail(position, "SWITCH needs a value and at least one case/result pair");
      const auto value = eval(0);
      if (std::holds_alternative<Frame>(value))
        fail(position, "SWITCH value must be a scalar or column");
      const bool has_default = args.size() % 2 == 0;
      const auto end = args.size() - (has_default ? 1 : 0);
      if (column(value)) {
        const auto rows = std::get<Shelf>(value).size();
        std::vector<Shelf> conditions;
        std::vector<Shelf> choices;
        conditions.reserve((end - 1) / 2);
        choices.reserve((end - 1) / 2);
        std::optional<bool> result_numeric;
        for (std::size_t i = 1; i < end; i += 2) {
          const auto condition = binary("==", value, eval(i), position);
          if (!column(condition)) fail(position, "SWITCH case comparison did not produce a column");
          auto choice = eval(i + 1);
          if (std::holds_alternative<std::monostate>(choice) ||
              std::holds_alternative<Frame>(choice))
            fail(position, "SWITCH case result must be a scalar or column");
          if (result_numeric && *result_numeric != numeric(choice))
            fail(position, "SWITCH results must have compatible types");
          result_numeric = numeric(choice);
          conditions.push_back(std::get<Shelf>(condition));
          choices.push_back(as_column(choice, rows));
        }
        try {
          const auto conds = pluss::msharp::RangeView::Of<Shelf>(conditions);
          const auto vals = pluss::msharp::RangeView::Of<Shelf>(choices);
          if (!has_default) return Shelf::select(conds, vals, pluss::null_t{});
          auto fallback = eval(args.size() - 1);
          if (std::holds_alternative<std::monostate>(fallback))
            return Shelf::select(conds, vals, pluss::null_t{});
          if (std::holds_alternative<Frame>(fallback) || numeric(fallback) != *result_numeric)
            fail(position, "SWITCH default must match the result type");
          return Shelf::select(conds, vals, as_column(fallback, rows));
        } catch (const pluss::Error& error) {
          if (std::string_view(error_text(error)).starts_with("Formula at character ")) throw;
          fail(position, error_text(error));
        }
      }
      for (std::size_t i = 1; i < end; i += 2) {
        if (truth(binary("==", value, eval(i), position), position)) return eval(i + 1);
      }
      return has_default ? eval(args.size() - 1) : FormulaValue(std::monostate{});
    }
    fail(position, "unknown control function");
  }

  void next() {
    while (cursor_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[cursor_]))) ++cursor_;
    const auto position = cursor_;
    if (cursor_ == source_.size()) { token_ = {TokenKind::End, {}, base_ + cursor_}; return; }
    const char c = source_[cursor_++];
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      // A column of a linked table is written table.column, so a dot followed by a letter stays inside the name.
      while (cursor_ < source_.size() &&
             (std::isalnum(static_cast<unsigned char>(source_[cursor_])) || source_[cursor_] == '_' ||
              (source_[cursor_] == '.' && cursor_ + 1 < source_.size() &&
               (std::isalpha(static_cast<unsigned char>(source_[cursor_ + 1])) || source_[cursor_ + 1] == '_')))) ++cursor_;
      token_ = {TokenKind::Identifier, std::string(source_.substr(position, cursor_ - position)), base_ + position};
      return;
    }
    if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && cursor_ < source_.size() &&
        std::isdigit(static_cast<unsigned char>(source_[cursor_])))) {
      while (cursor_ < source_.size() &&
             (std::isdigit(static_cast<unsigned char>(source_[cursor_])) || source_[cursor_] == '.')) ++cursor_;
      if (cursor_ < source_.size() && (source_[cursor_] == 'e' || source_[cursor_] == 'E')) {
        ++cursor_;
        if (cursor_ < source_.size() && (source_[cursor_] == '+' || source_[cursor_] == '-')) ++cursor_;
        while (cursor_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[cursor_]))) ++cursor_;
      }
      token_ = {TokenKind::Number, std::string(source_.substr(position, cursor_ - position)), base_ + position};
      return;
    }
    if (c == '"' || c == '\'') {
      std::string value;
      bool closed = false;
      while (cursor_ < source_.size()) {
        char next_char = source_[cursor_++];
        if (next_char == c) { closed = true; break; }
        if (next_char == '\\') {
          if (cursor_ == source_.size()) fail(base_ + position, "unfinished string escape");
          next_char = source_[cursor_++];
          if (next_char == 'n') next_char = '\n';
          else if (next_char == 't') next_char = '\t';
        }
        value += next_char;
      }
      if (!closed) fail(base_ + position, "unterminated string");
      token_ = {TokenKind::Text, std::move(value), base_ + position};
      return;
    }
    for (const auto& [glyph, symbol] : {std::pair{"×", "*"}, {"÷", "/"}, {"−", "-"}}) {
      if (source_.substr(position).starts_with(glyph)) {
        cursor_ = position + std::string_view(glyph).size();
        token_ = {TokenKind::Symbol, symbol, base_ + position};
        return;
      }
    }
    std::string op(1, c);
    if (cursor_ < source_.size() &&
        ((c == '<' || c == '>' || c == '=' || c == '!') && source_[cursor_] == '=' ||
         (c == '&' && source_[cursor_] == '&') || (c == '|' && source_[cursor_] == '|'))) op += source_[cursor_++];
    token_ = {TokenKind::Symbol, std::move(op), base_ + position};
  }

  void expect(std::string_view symbol) {
    if (token_.text != symbol) fail(token_.position, "expected '" + std::string(symbol) + "'");
    next();
  }

  static int precedence(std::string_view symbol) {
    if (symbol == "OR" || symbol == "||") return 1;
    if (symbol == "AND" || symbol == "&&") return 2;
    if (symbol == "==" || symbol == "!=" || symbol == "<" || symbol == "<=" || symbol == ">" || symbol == ">=") return 3;
    if (symbol == "+" || symbol == "-") return 4;
    if (symbol == "*" || symbol == "/") return 5;
    return 0;
  }

  FormulaValue expression(int minimum) {
    if (++depth_ > EditorPolicy::max_formula_depth) fail(token_.position, "formula is nested too deeply");
    auto left = unary();
    while (true) {
      auto op = upper(token_.text);
      const int priority = precedence(op);
      if (priority < minimum) break;
      const auto position = token_.position;
      next();
      auto right = expression(priority + 1);
      if (op == "&&") op = "AND";
      if (op == "||") op = "OR";
      left = binary(op, std::move(left), std::move(right), position);
    }
    --depth_;
    return left;
  }

  FormulaValue unary() {
    if (token_.text == "+" || token_.text == "-" || upper(token_.text) == "NOT") {
      const auto op = upper(token_.text);
      const auto position = token_.position;
      next();
      auto value = unary();
      if (!numeric(value)) fail(position, "unary operator requires a number or Boolean");
      if (op == "+") return value;
      if (op == "-") return binary("*", -1.0, std::move(value), position);
      return binary("==", std::move(value), 0.0, position);
    }
    return primary();
  }

  FormulaValue primary() {
    const auto current = token_;
    if (current.kind == TokenKind::Number) {
      next();
      try {
        std::size_t used = 0;
        const auto value = std::stod(current.text, &used);
        if (used == current.text.size() && std::isfinite(value)) return value;
      } catch (const std::exception&) {}
      fail(current.position, "invalid numeric literal");
    }
    if (current.kind == TokenKind::Text) { next(); return current.text; }
    if (current.text == "(") {
      next();
      auto value = expression(1);
      expect(")");
      return value;
    }
    // [field] and data[field] follow the same range and column resolution path.
    if (current.kind == TokenKind::Identifier || current.text == "[") {
      const bool shorthand = current.text == "[";
      if (!shorthand) next();
      const auto name = shorthand ? std::string("DATA") : upper(current.text);
      if (name == "TRUE") return 1.0;
      if (name == "FALSE") return 0.0;
      if (name == "NONE") return std::monostate{};
      if (name == "DATA" && token_.text == "[") {
        next();
        if (token_.kind != TokenKind::Identifier && token_.kind != TokenKind::Text)
          fail(token_.position, "expected a column name");
        const auto feature = token_.text;
        next();
        std::optional<std::string> last_feature;
        if (token_.text == ":") {
          next();
          if (token_.kind != TokenKind::Identifier && token_.kind != TokenKind::Text)
            fail(token_.position, "expected the last column name");
          last_feature = token_.text;
          next();
        }
        std::optional<FormulaValue> first_row;
        std::optional<FormulaValue> last_row;
        bool range = false;
        if (token_.text == ",") {
          next();
          first_row = expression(1);
          if (token_.text == ":") {
            range = true;
            next();
            last_row = expression(1);
          }
        }
        expect("]");
        const auto features = frame_.features();
        const auto first = std::find(features.begin(), features.end(), feature);
        if (first == features.end())
          fail(current.position, "unknown column '" + feature + "'");
        if (last_feature) {
          const auto last = std::find(features.begin(), features.end(), *last_feature);
          if (last == features.end()) fail(current.position, "unknown column '" + *last_feature + "'");
          if (last < first) fail(current.position, "column range ends before it starts");
          std::vector<std::pair<std::string, Shelf>> selected;
          selected.reserve(static_cast<std::size_t>(last - first + 1));
          for (auto it = first; it != last + 1; ++it)
            selected.emplace_back(*it, frame_.features(*it));
          auto result = Frame(std::move(selected));
          if (!first_row) return result;
          const auto start = row_index(*first_row, result.ncases(), current.position);
          if (!range) return result.slice(start, start + 1);
          const auto stop = row_index(*last_row, result.ncases(), current.position);
          if (stop < start) fail(current.position, "row range ends before it starts");
          return result.slice(start, stop + 1);
        }
        auto values = frame_.features(feature);
        if (!first_row) return values;
        const auto start = row_index(*first_row, values.size(), current.position);
        if (range) {
          const auto stop = row_index(*last_row, values.size(), current.position);
          if (stop < start) fail(current.position, "row range ends before it starts");
          return values.slice(start, stop + 1);
        }
        if (!pluss::table::detail::valid_at(values, start))
          fail(current.position, "selected cell is null");
        const auto selected = values.take(std::vector<std::int64_t>{start}).value();
        if (values.kind() == Kind::Series) return selected.to_dbl();
        return selected.to_str();
      }
      if (token_.text == "(") {
        const auto& fn = lookup_function(name, current.position);
        if (!fn.run)
          return special_call(name, current.position, token_.position - base_);
        next();
        std::vector<FormulaValue> args;
        if (token_.text != ")") {
          do {
            args.push_back(expression(1));
            if (token_.text != ",") break;
            next();
          } while (true);
        }
        expect(")");
        return call(fn, args, current.position);
      }
      if (const auto it = variables_.find(name); it != variables_.end()) return it->second;
      fail(current.position, "unknown name '" + current.text + "'; use data[column] for a column");
    }
    fail(current.position, "expected a value, column, or function");
  }

  std::string_view source_;
  const pluss::table::DataFrame& frame_;
  std::size_t base_ = 0;
  std::size_t nesting_ = 0;
  std::size_t cursor_ = 0;
  std::size_t depth_ = 0;
  Token token_{TokenKind::End, {}, 0};
  std::map<std::string, FormulaValue> variables_;
};

} // namespace

const std::string& formula_functions_json() {
  static const std::string catalogue = [] {
    std::string json = "[";
    for (const auto& fn : functions) {
      if (json.size() > 1) json += ',';
      std::string parameters;
      for (const auto parameter : fn.parameters) {
        if (!parameters.empty()) parameters += ", ";
        parameters += parameter;
      }
      json += detail::json_object({{"name", std::string(fn.name)}, {"category", std::string(fn.category)},
                                  {"parameters", parameters}});
    }
    return json + ']';
  }();
  return catalogue;
}

FormulaValue evaluate_formula(std::string_view expression, const pluss::table::DataFrame& frame) {
  if (expression.empty()) fail(0, "enter a formula");
  return Parser(expression, frame).run();
}

double evaluate_measure(std::string_view expression, const pluss::table::DataFrame& frame) {
  const auto result = evaluate_formula(expression, frame);
  if (const auto* value = std::get_if<double>(&result)) return *value;
  fail(0, "a measure must return one numeric value; use an aggregate such as SUM or COUNT");
}

} // namespace pluss::bi::editor
