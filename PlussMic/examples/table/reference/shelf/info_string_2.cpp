#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})).name("sales");

  auto out = scores.info_string();
  std::cout << out; std::cout << "\n";
  return 0;
}
