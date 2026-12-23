#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"count", Shelf(pluss::make_series({3, 14, 159}))},
      {"price", Shelf(pluss::make_series({1.5, 2.25, 3.0}))},
  });
  std::cout << df.cast().note() << "\n";
  return 0;
}
