#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stats = DataFrame({
      {"id",          Shelf(pluss::make_series({1, 2, 3}))},
      {"sales_2023",  Shelf(pluss::make_series({100.0, 150.0, 120.0}))},
      {"sales_2024",  Shelf(pluss::make_series({110.0, 130.0, 140.0}))},
      {"region",      Shelf(pluss::make_note({"East", "West", "East"}))},
  });
  DataFrame bad;
  try {
    auto renamed = bad.feataxis().prefix("q_");
  } catch (const pluss::Error& e) {
    std::cout << "feataxis: " << e.message() << "\n";
  }
  return 0;
}
