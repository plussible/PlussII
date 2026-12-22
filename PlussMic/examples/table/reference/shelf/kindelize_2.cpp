#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b", "c"}));
  auto stream = t.kindelize();
  std::cout << stream << "\n";
  return 0;
}
