#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  auto facets = df.contingency({"city", "channel", "weekend"})
                   .facet({"city"}, {"channel"});

  std::cout << facets.depth() << "\n";
  for (auto label : facets.axis0_labels()->as_note().vector()) {
    std::cout << label << "\n";
  }
  return 0;
}
