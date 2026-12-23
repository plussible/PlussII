#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_note({"A", "BB", "CCCC"}));
  auto out2 = codes.nt().pad(6, TextAlign::Center, '.');
  std::cout << out2; std::cout << "\n";
  return 0;
}
