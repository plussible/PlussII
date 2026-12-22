#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  DataFrame bad;
  try {
    auto ct = bad.contingency({"city"}, {"channel", "weekend"});
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
