#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  auto scalar_ct = df.contingency({"city", "channel"})
                    .slice({{"city", "A"}, {"channel", "Card"}});
  std::cout << scalar_ct.ndim() << "\n";
  return 0;
}
