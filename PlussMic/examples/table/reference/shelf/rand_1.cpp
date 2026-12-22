#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool))
                   .label().set(Shelf(pluss::make_note({"x", "y", "z"})));

  auto forward = left.land(right);
  auto reflected = left.rand(right);
  std::cout << forward << "\n" << reflected;
  return 0;
}
