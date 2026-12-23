#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  auto out = paths.nt().split("/");
  std::cout << out; std::cout << "\n";
  return 0;
}
