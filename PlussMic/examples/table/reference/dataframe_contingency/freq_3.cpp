#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"B", "B", "B", "A", "A"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Cash", "Card", "Cash"}))},
  });

  auto out = df.contingency("city", "channel")
               .share()
               .freq()
               .to_frame();
  std::cout << out; std::cout << "\n";
  return 0;
}
