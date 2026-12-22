#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto out = shelf.as_duration();
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
