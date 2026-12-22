#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  pluss::kindle::KindelizePolicy policy;
  policy.materialize_label = true;
  policy.label_key = "day";
  const auto archive = data.kindelize(policy);
  const auto catalog = archive.catalog(0);
  for (const auto& key : catalog.keys()) std::cout << key << "\n";
  return 0;
}
