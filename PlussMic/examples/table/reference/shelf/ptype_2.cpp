#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  std::cout << t.ptype() << "\n";
  return 0;
}
