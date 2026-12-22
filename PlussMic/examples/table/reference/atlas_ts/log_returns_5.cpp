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
    std::cout << data.ts().log_returns(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
