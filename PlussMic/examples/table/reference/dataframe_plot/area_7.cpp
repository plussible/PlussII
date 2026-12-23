#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().area("month", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "area: " << e.message() << "\n";
  }
  return 0;
}
