#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
                      .label().set(Shelf(pluss::make_note({"10", "10", "x"}),
                                          pluss::make_series(std::vector<bool>{true, true, false})));

  std::cout << with_gap.label().freq();
  std::cout << with_gap.label().freq(0, false);
  return 0;
}
