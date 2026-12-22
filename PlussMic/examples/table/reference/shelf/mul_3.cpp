#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));
  auto out_repeat = word.mul(3.0);
  std::cout << out_repeat; std::cout << "\n";
  return 0;
}
