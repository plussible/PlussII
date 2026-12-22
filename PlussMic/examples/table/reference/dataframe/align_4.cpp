#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));

  auto target = Shelf(pluss::make_note({"p2", "p4", "p1"}));
  DataFrame bad;
  try {
    auto reindexed = bad.align(target);
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
