#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  DataFrame::ContingencyOptions options;
  options.separator = " -> ";

  auto ct = df.contingency({"city", "channel", "weekend"});
  std::cout << ct.to_frame({"city"}, {"channel"}, options);
  return 0;
}
