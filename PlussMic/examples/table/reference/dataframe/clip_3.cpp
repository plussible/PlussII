#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.clip(-1.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
