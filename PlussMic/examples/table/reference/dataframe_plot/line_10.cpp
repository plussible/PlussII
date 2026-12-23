#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0}))},
  });
  auto chart = traffic.plot().line({.features = {.include_features = {"web", "email"}}});
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
