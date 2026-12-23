#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().area_stacked("month", {"sales", "returns_cost"});
  } catch (const pluss::Error& e) {
    std::cout << "area_stacked: " << e.message() << "\n";
  }
  return 0;
}
