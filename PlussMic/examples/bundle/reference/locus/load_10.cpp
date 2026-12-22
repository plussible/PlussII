#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Locus;
using pluss::table::DataFrame;
using pluss::bundle::locus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  pluss::table::DataFrame({{"id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}, {"label", pluss::table::Shelf(pluss::make_note({"a", "b"}))}}).save_csv("raw/codes.csv", pluss::loader::Config{{"sep", ";"}});
  LoadOptions options;
  options.config = pluss::loader::Config{{"sep", ";"}};
  const auto data = Locus::load("raw", options);
  std::cout << data.catalog("codes").nkeys() << "\n";
  return 0;
}
