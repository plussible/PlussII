#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  auto out = df.contingency({"city", "channel", "weekend"})
               .slice({{"weekend", "yes"}})
               .condition({"city"})
               .to_frame({"city"}, {"channel"});
  std::cout << out; std::cout << "\n";
  return 0;
}
