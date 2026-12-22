#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto out = values.map([](const ShelfValue& v) -> ShelfValue {
      if (v.to_dbl() < 1.5) {
        return ShelfValue(Shelf(pluss::make_series({v.to_dbl()})));
      }
      return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{"x"})));
    });
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
