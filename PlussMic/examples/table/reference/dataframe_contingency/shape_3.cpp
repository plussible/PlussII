#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  DataFrame bad;
  try {
    const auto shape = bad.contingency("city", "channel").shape();
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
