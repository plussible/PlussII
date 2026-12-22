#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().ncases() == data.frame(0).ncases()) << "\n";
  return 0;
}
