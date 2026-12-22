#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

    auto sales = DataFrame({
        {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
        {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
    });
  DataFrame bad;
  try {
      auto chart = bad.plot().line("month", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
