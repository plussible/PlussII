#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto text = Shelf(pluss::make_note({"1500000000", "-250"}));

  std::cout << text.cast().duration();
  return 0;
}
