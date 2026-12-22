#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto names = Shelf(pluss::make_note({" Ada ", "BOLA", " chen "}));
  Shelf bad;
  try {
    auto out = Shelf(bad.as_note().strip().lower());
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
