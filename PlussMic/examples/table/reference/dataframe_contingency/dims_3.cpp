#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  auto ct = df.contingency({"city", "channel", "weekend"});
  const auto sliced = ct.slice({{"weekend", "yes"}}).dims();
  const auto collapsed = ct.marginalize({"channel"}).dims();

  std::cout << "[" << sliced[0] << ", " << sliced[1] << "]\n";
  std::cout << "[" << collapsed[0] << ", " << collapsed[1] << "]\n";
  return 0;
}
