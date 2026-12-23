#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"score", Shelf(pluss::make_series({71.0, 85.0, 90.0, 63.0, 78.0, 82.0, 95.0, 68.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().bootstrap("score");
  } catch (const pluss::Error& e) {
    std::cout << "bootstrap: " << e.message() << "\n";
  }
  return 0;
}
