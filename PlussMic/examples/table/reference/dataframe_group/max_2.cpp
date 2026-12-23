#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"amount", Shelf(pluss::make_series({100.0, 250.0, 80.0, 120.0}))},
      {"units", Shelf(pluss::make_series({5.0, 1.0, 3.0, 4.0}))},
  });

  auto out2 = wide.group().by({"region"}).max({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
