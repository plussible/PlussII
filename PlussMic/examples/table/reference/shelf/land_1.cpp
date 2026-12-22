#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool))
                   .label().set(Shelf(pluss::make_note({"x", "y", "z"})));

  auto out = left.land(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
