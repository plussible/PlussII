#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(pluss::make_series({100.0, 150.0, 200.0, 90.0}))
                      .label().set(Shelf(pluss::make_note({"10", "x", "20", "10"}),
                                          pluss::make_series(std::vector<bool>{true, false, true, true})));

  std::cout << with_gap.label().distinct();
  std::cout << with_gap.label().distinct(false);
  return 0;
}
