#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  auto ct = df.contingency({"city", "channel", "weekend"});
  std::cout << ct.ndim() << "\n";
  std::cout << ct.slice({{"weekend", "yes"}}).ndim() << "\n";
  return 0;
}
