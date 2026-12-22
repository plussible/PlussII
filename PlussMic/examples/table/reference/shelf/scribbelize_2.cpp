#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b", "c"}));
  auto slot = t.scribbelize();
  std::cout << slot << "\n";
  return 0;
}
