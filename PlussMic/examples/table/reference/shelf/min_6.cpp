#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  Shelf bad;
  try {
    auto out2 = bad.min();
  } catch (const pluss::Error& e) {
    std::cout << "min: " << e.message() << "\n";
  }
  return 0;
}
