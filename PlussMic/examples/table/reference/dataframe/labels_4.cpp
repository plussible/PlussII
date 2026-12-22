#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  DataFrame bad;
  try {
    auto labels = bad.labels().values();
  } catch (const pluss::Error& e) {
    std::cout << "labels: " << e.message() << "\n";
  }
  return 0;
}
