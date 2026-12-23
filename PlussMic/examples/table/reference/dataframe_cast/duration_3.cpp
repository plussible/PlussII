#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto floats = DataFrame({{"x", Shelf(pluss::make_series({1.5, 2.5}))}});

  try {
    auto out = floats.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
