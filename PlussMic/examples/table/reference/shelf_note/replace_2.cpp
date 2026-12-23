#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "aardvark", "xyz"}));
  auto out2 = words.nt().replace("a", "X", {.limit = 2});
  std::cout << out2; std::cout << "\n";
  return 0;
}
