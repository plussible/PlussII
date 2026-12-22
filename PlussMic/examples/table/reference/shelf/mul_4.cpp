#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));
  Shelf bad;
  try {
    auto out_repeat = bad.mul(3.0);
  } catch (const pluss::Error& e) {
    std::cout << "mul: " << e.message() << "\n";
  }
  return 0;
}
