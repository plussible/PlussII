#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("catalog_demo.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Catalog::load_labeled("catalog_demo.csv", "city", options) << "\n";
  return 0;
}
