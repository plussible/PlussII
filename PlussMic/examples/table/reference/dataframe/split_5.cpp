#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto panel = DataFrame(
      {
          {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "C"}))},
          {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Card", "Cash"}))},
          {"amount", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
          {"score", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      },
      Shelf(pluss::make_note({"r0", "r1", "r2", "r3", "r4"})));
  auto first = panel.split(0.4, 7);
  auto second = panel.split(0.4, 7);
  auto all_left = panel.split(0.0);
  auto all_right = panel.split(1.0);

  std::cout << all_left.first.ncases() << ", " << all_left.second.ncases() << "\n";
  std::cout << all_right.first.ncases() << ", " << all_right.second.ncases() << "\n";
  return 0;
}
