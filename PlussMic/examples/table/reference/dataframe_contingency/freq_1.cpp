#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  auto out = df.contingency("city", "channel")
               .share()
               .freq()
               .to_frame();
  std::cout << out; std::cout << "\n";
  return 0;
}
