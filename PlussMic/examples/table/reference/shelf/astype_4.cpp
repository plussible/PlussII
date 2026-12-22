#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"4", "oops", "6"}));
  Shelf bad;
  try {
    auto out = bad.astype(pluss::codem::ScalarType::Int64);
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
