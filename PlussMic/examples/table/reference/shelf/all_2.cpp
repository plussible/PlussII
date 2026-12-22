#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{true, false, true}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = masked.all();
  std::cout << out2.to_str();
  return 0;
}
