// Time-series functions read the rows in the order of the table.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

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
  const DataFrame data({
      {"Price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 108.9, 110.0}))},
  });

  show(out, data, "CUMSUM([Price])");
  show(out, data, "LAG([Price], 1)");
  show(out, data, "LEAD([Price], 1)");
  show(out, data, "DIFF([Price], 1)");
  show(out, data, "MOVAVG([Price], 2)");
  show(out, data, "RETURNS([Price], 1)");
  show(out, data, "LOGRETURNS([Price], 1)");
  show(out, data, "RANK([Price])");
  show(out, data, "DENSERANK([Price])");
  return 0;
}
