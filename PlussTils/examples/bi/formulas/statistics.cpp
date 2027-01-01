// Statistics: each returns one number for the whole column, except ZSCORE, which gives one value per row.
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
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0, 100.0}))},
      {"Cost", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
  });

  show(out, data, "SUM([Sales])");
  show(out, data, "MEAN([Sales])");
  show(out, data, "MEDIAN([Sales])");
  show(out, data, "STDEV([Sales])");
  show(out, data, "MAD([Sales])");
  show(out, data, "PERCENTILE([Sales], 90)");
  show(out, data, "IQR([Sales])");
  show(out, data, "CORR([Cost], [Sales])");
  show(out, data, "SPEARMAN([Cost], [Sales])");
  show(out, data, "COUNT([Sales])");
  show(out, data, "NDISTINCT([Cost])");
  show(out, data, "ZSCORE([Cost])");
  show(out, data, "[Sales] / SUM([Sales])");
  return 0;
}
