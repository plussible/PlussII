#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  auto none = frame.slice(0, 0);
  DataFrame bad;
  try {
    std::cout << bad.nfeatures() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nfeatures: " << e.message() << "\n";
  }
  return 0;
}
