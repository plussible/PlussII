#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_txt("catalog_rows.txt");
  std::cout << Catalog::load_txt("catalog_rows.txt", pluss::loader::config_from({{"ncases", 2}})) << "\n";
  return 0;
}
