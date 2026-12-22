#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = Shelf(pluss::make_note({"a", "b", "a", "c", "b"}));
  auto counts = ids.freq();                       // case labels: a, b, c
  auto repeats = counts.filter(counts.gt(1.0));   // keep counts > 1
  std::cout << repeats; std::cout << "\n";
  return 0;
}
