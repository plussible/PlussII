#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  Shelf bad;
  try {
    auto out5 = bad.replace(404.0, 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
