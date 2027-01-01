// Missing values: a gap (NULL) is a mask, NaN and infinity are values; each group of functions treats them apart.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>
#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  const DataFrame data({
      {"Gaps", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series(std::vector<bool>{true, false, false, true}))},
      {"Mixed", Shelf(pluss::make_series({1.0, nan, std::numeric_limits<double>::infinity(), 4.0}))},
  });

  show(out, data, "ISNULL([Gaps])");
  show(out, data, "COALESCE([Gaps], 0)");
  show(out, data, "FFILL([Gaps])");
  show(out, data, "BFILL([Gaps])");
  show(out, data, "INTERPOLATE([Gaps])");
  show(out, data, "ISNAN([Mixed])");
  show(out, data, "ISINF([Mixed])");
  show(out, data, "ISFINITE([Mixed])");
  return 0;
}
