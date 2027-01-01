// Mistakes that are easy to make, and what each shows.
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
      {"Signed", Shelf(pluss::make_series({-27.0, -8.0, 8.0, 27.0}))},
      {"A", Shelf(pluss::make_series({3.0, 1.0, 5.0, 2.0}))},
      {"B", Shelf(pluss::make_series({2.0, 4.0, 1.0, 6.0}))},
  });

  show(out, data, "SQRT(Sales)");
  show(out, data, "POW([Signed], 0.5)");
  show(out, data, "CBRT([Signed])");
  show(out, data, "PERCENTILE([Sales], 0.9)");
  show(out, data, "PERCENTILE([Sales], 90)");
  show(out, data, "PERCENTILE([Sales], 150)");
  show(out, data, "IF([A] > [B], [A], [B])");
  show(out, data, "MAX([A], [B])");
  return 0;
}
