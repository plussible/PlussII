#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  std::cout << tagged; std::cout << "\n";

  auto plain = tagged.label().reset();
  std::cout << plain; std::cout << "\n";
  std::cout << plain.label().has();
  return 0;
}
