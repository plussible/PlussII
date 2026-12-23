#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // "café" - "e" + a combining acute accent (decomposed form)
  auto decomposed = Shelf(pluss::make_note({"café"}));
  auto out = decomposed.nt().normalize();  // -> "café" as one precomposed codepoint
  std::cout << (out == Shelf(pluss::make_note({"café"})));
  return 0;
}
