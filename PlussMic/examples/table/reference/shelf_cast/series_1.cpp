#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto texts = Shelf(pluss::make_note({"1.0", "2.0", "3.0"}));

  std::cout << texts.cast().series();
  return 0;
}
