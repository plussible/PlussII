#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  const auto full = df.contingency({"city", "channel", "weekend"}).shape();
  const auto collapsed = df.contingency({"city", "channel", "weekend"})
                             .marginalize({"weekend"})
                             .shape();

  std::cout << "[" << full[0] << ", " << full[1] << ", " << full[2] << "]\n";
  std::cout << "[" << collapsed[0] << ", " << collapsed[1] << "]\n";
  return 0;
}
