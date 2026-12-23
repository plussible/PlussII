#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labels = DataFrame({
      {"label", Shelf(pluss::make_note({"Price: \xE2\x82\xAC""50", "Cost: $20", "Fee: \xC2\xA3""5"}))},
  });

  auto out2 = labels.nt().length();
  std::cout << out2; std::cout << "\n";
  return 0;
}
