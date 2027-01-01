// Math functions on columns: each formula returns one value for every row.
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
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0}))},
      {"Cost", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"Share", Shelf(pluss::make_series({0.1, 0.25, 0.5, 0.9}))},
      {"Signed", Shelf(pluss::make_series({-27.0, -8.0, 8.0, 27.0}))},
  });

  show(out, data, "POW([Sales], 2)");
  show(out, data, "POW([Sales], 0.5)");
  show(out, data, "RECIP([Cost])");
  show(out, data, "SQRT([Sales])");
  show(out, data, "CBRT([Signed])");
  show(out, data, "HYPOT([Sales], [Cost])");
  show(out, data, "MOD([Sales], 7)");
  show(out, data, "EXP2([Cost])");
  show(out, data, "LOGIT([Share])");
  show(out, data, "SIGMOID([Cost])");
  show(out, data, "FRAC([Share] * 7)");
  show(out, data, "ROUND([Share] * 10)");
  show(out, data, "CLIP([Sales], 5, 20)");
  show(out, data, "LGAMMA([Cost])");
  show(out, data, "ERF([Share])");
  return 0;
}
