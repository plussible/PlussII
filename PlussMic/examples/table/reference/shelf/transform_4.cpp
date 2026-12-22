#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto inferred = scores.transform([](const Shelf&) {
    return Shelf(pluss::make_series({7.0, 8.0}));
  }, ResultShape::Infer);

  auto expanded = scores.transform([](const Shelf&) {
    return Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  }, ResultShape::Expand);

  std::cout << inferred << "\n\n" << expanded;
  return 0;
}
