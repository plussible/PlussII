// Text and date functions.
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
      {"Name", Shelf(pluss::make_note(std::vector<std::string>{"  ada lovelace ", "GRACE HOPPER", "alan"}))},
      {"When", Shelf(pluss::make_timeline({"2023-01-05", "2023-04-20", "2024-07-09"}))},
  });

  show(out, data, "TRIM([Name])");
  show(out, data, "UPPER([Name])");
  show(out, data, "PROPER(TRIM([Name]))");
  show(out, data, "LEN([Name])");
  show(out, data, "CONCAT(TRIM([Name]), '!')");
  show(out, data, "YEAR([When])");
  show(out, data, "QUARTER([When])");
  show(out, data, "MONTH([When])");
  show(out, data, "DAY([When])");
  show(out, data, "WEEKDAY([When])");
  return 0;
}
