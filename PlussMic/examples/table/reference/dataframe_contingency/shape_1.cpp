#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  const auto shape = df.contingency("city", "channel").shape();
  std::cout << "[" << shape[0] << ", " << shape[1] << "]\n";
  return 0;
}
