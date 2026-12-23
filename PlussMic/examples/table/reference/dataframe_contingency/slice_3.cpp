#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flags = DataFrame({
      {"segment", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"active",  Shelf(pluss::make_series({true, false, true, false}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Cash", "Card", "Cash"}))},
  });

  auto out = flags.contingency({"segment", "active", "channel"})
               .slice("active", true)
               .to_frame({"segment"}, {"channel"});
  std::cout << out; std::cout << "\n";
  return 0;
}
