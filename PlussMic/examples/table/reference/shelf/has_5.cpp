#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = Shelf(pluss::make_note({"H-104", "H-887", "H-104", "H-231"}));
  auto counts = ids.freq();               // values: 2, 1, 1 ; case labels: H-104, H-887, H-231

  auto wrong = ids.has(counts);           // tests "H-104" against 2, 1, 1 -> all false
  std::cout << wrong; std::cout << "\n";

  auto right = ids.has(counts.label().values());  // tests against H-104, H-887, H-231
  std::cout << right; std::cout << "\n";
  return 0;
}
