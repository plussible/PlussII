#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  auto out2 = words.max();
  std::cout << out2.to_str();
  return 0;
}
