#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"B", "B", "B", "A", "A"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Cash", "Card", "Cash"}))},
      {"weekend", Shelf(pluss::make_note({"yes", "yes", "no", "no", "no"}))},
  });

  auto facets = df.contingency({"city", "channel", "weekend"})
                   .facet({"city"}, {"channel"});
  std::cout << facets; std::cout << "\n";
  return 0;
}
