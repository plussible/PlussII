#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "aardvark", "xyz"}));
  auto out3 = words.replace("a", "X", {.limit = 2});
  std::cout << out3; std::cout << "\n";
  return 0;
}
