#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // "café" - "e" + a combining acute accent (decomposed form)
  auto decomposed = Shelf(pluss::make_note({"café"}));
  Shelf bad;
  try {
    auto out = bad.nt().normalize();
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
