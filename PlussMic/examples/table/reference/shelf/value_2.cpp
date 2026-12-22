#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto label = Shelf(pluss::make_note({"Accra"}));
  std::cout << label.value().to_str();
  return 0;
}
