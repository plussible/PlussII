#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  auto target = Shelf(pluss::make_note({"p2", "p4", "p1"}));
  auto out = prices.align(DataFrame::AlignSpec{
      .label = target,
      .features = {"price", "bonus"},
      .fill = 0.0,
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
