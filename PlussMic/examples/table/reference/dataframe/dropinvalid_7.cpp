#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.dropinvalid();
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
