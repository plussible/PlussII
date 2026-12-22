#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = scores.fold([](const Shelf& t) {
    return Shelf(pluss::make_series({t.sum().to_dbl()}));
  }, ResultShape::Reduce);
  std::cout << out; std::cout << "\n";
  return 0;
}
