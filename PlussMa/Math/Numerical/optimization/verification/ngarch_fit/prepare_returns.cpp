// Reads the raw returns file (columns exret and Date, the date written as the whole number yyyymmdd) with the DataFrame,
// turns Date into a real date, checks the series, and writes the file the NGARCH fits read: header "date,ret", ISO dates.
//   prepare_returns <raw returns.csv> <output returns.csv>
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::DataFrame;

int main(int argc, char **argv) {
  if (argc < 3) { std::cerr << "usage: prepare_returns <raw csv> <output csv>\n"; return 2; }
  try {
    auto raw = DataFrame::load_csv(argv[1]);
    std::cout << "read " << raw.ncases() << " rows, " << raw.nfeatures() << " features\n";
    // Date arrives as a whole number; its decimal digits are the text yyyymmdd.
    const auto digits = raw.features("Date").as_series().items<std::int64_t>();
    std::vector<std::string> text;
    text.reserve(digits.size());
    for (const auto d : digits) text.push_back(std::to_string(d));
    const pluss::table::Shelf dates = pluss::table::Shelf(pluss::make_note(text))
                           .cast(pluss::table::ShelfCastOptions{.format = "%Y%m%d", .invalid = pluss::table::ParseInvalid::Null})
                           .timeline();
    const pluss::table::Shelf ret_column = raw.features("exret");
    std::vector<std::pair<std::string, pluss::table::Shelf>> columns;
    columns.emplace_back("date", dates);
    columns.emplace_back("ret", ret_column);
    DataFrame typed(columns);
    const auto r = typed.features("ret").as_series();
    std::cout << "returns: mean " << r.mean().item<double>() << " std " << r.std().item<double>() << " min " << r.min().item<double>() << " max "
              << r.max().item<double>() << "\n";
    typed.save_csv(argv[2]);
    std::cout << typed.head(3).to_string() << "\n";
  } catch (const pluss::Error &e) {
    std::cout << "error: " << e.message() << "\n";
    return 1;
  }
}
