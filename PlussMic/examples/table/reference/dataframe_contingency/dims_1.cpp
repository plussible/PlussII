#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  const auto dims = df.contingency({"city", "channel", "weekend"}).dims();
  std::cout << "[" << dims[0] << ", " << dims[1] << ", " << dims[2] << "]\n";
  return 0;
}
