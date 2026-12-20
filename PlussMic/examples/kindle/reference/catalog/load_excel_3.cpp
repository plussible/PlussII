#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_excel("catalog_sheet.xlsx");
  pluss::loader::ReadExcelOptions options;
  options.sheet_index = 0;
  std::cout << Catalog::load_excel("catalog_sheet.xlsx", options) << "\n";
  return 0;
}
