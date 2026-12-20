#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  const auto joined = people.join(scores, spec);
  const auto [hits, misses] = Catalog::cache_stats();
  std::cout << hits << " " << misses << "\n";
  return 0;
}
