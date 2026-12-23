#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"#203930", "##7788", "4455##"}));
  Shelf bad;
  try {
    auto out = bad.nt().rstrip("#");
  } catch (const pluss::Error& e) {
    std::cout << "rstrip: " << e.message() << "\n";
  }
  return 0;
}
