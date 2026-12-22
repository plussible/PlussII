#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
      .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  auto right = Shelf(pluss::make_series({30.0, 10.0, 20.0}))
      .label().set(Shelf(pluss::make_note({"c", "a", "b"})));

  auto aligned = left.corr(right);
  std::cout << aligned; std::cout << "\n";
  return 0;
}
