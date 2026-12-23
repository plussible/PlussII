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
    std::cout << bad.contingency("city", "channel").ndim() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndim: " << e.message() << "\n";
  }
  return 0;
}
