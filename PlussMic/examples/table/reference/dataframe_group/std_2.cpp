#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "North", "South"}))},
      {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 50.0}))},
      {"units", Shelf(pluss::make_series({1.0, 3.0, 5.0, 7.0}))},
  });

  auto out2 = wide.group().by({"region"}).std({"units"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
