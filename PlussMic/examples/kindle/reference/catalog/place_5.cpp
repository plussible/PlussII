#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.place("new", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
