#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto monthly = DataFrame({
      {"jan_sales", Shelf(pluss::make_series({100.0, 200.0}))},
      {"feb_sales", Shelf(pluss::make_series({150.0, 250.0}))},
  });
  DataFrame bad;
  try {
    auto stacked = bad.stack();
  } catch (const pluss::Error& e) {
    std::cout << "stack: " << e.message() << "\n";
  }
  return 0;
}
