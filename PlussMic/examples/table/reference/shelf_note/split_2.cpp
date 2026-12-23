#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  auto out2 = paths.nt().split("/", 1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
