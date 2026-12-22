#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));
  auto mask = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  DataFrame bad;
  try {
    auto out = bad.rand(mask);
  } catch (const pluss::Error& e) {
    std::cout << "rand: " << e.message() << "\n";
  }
  return 0;
}
