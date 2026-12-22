#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    std::function<Shelf(const Shelf&)> empty_fn;
    auto out = shelf.flow(empty_fn);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
