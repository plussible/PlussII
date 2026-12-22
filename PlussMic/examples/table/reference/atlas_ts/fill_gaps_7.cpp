#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"a", "b"}))}}),
  });
  try {
    std::cout << data.ts().fill_gaps().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
