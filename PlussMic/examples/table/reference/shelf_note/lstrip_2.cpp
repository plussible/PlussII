#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"#203930", "##7788", "4455##"}));
  Shelf bad;
  try {
    auto out = bad.nt().lstrip("#");
  } catch (const pluss::Error& e) {
    std::cout << "lstrip: " << e.message() << "\n";
  }
  return 0;
}
