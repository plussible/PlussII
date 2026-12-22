#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw = DataFrame({
      {"units", Shelf(pluss::make_note({"2", "5", "1"}))},
  });
  std::cout << raw.astype(pluss::ScalarType::Float64) << "\n";
  return 0;
}
