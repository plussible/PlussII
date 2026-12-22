#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = scores.fold([](const Shelf& t) {
    return t.astype(pluss::codem::ScalarType::Float64) * 2.0;
  }, ResultShape::Preserve);
  std::cout << out; std::cout << "\n";
  return 0;
}
