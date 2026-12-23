#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"region",  Shelf(pluss::make_note({"East", "West", "East"}))},
  });

  try {
    auto bad = tagged.plot().corr_heatmap({"revenue", "region"});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
