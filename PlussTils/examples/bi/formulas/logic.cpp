// Logic and range functions.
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
      {"Region", Shelf(pluss::make_note(std::vector<std::string>{"East", "West", "East", "North"}))},
  });

  show(out, data, "IF([Sales] > 10, 'big', 'small')");
  show(out, data, "SWITCH([Region], 'East', 1, 'West', 2, 0)");
  show(out, data, "LET(k, 3, [Sales] * k)");
  show(out, data, "FOR([Sales], SUM(ITEM), 0)");
  show(out, data, "PICK([Sales], 1, 4)");
  show(out, data, "FILTER([Sales], [Region] == 'East')");
  show(out, data, "ROWS([Sales])");
  return 0;
}
