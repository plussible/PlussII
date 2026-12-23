#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = entries.nt().partition("=", "kv");
  std::cout << out2; std::cout << "\n";
  return 0;
}
