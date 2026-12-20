#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::DataFrame::GroupOptions options;
  options.dropnull = false;
  std::cout << data.group(options).by("city").count() << "\n";
  return 0;
}
