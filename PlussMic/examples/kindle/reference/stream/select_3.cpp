#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto yes = pluss::table::Shelf(pluss::make_series({true, true}));
  const auto a = Stream(pluss::make_series({1.0, 2.0}));
  const auto b = Stream(pluss::make_series({10.0, 20.0}));
  std::cout << Stream::select({yes, yes}, {a, b}, b).to_string() << "\n";
  return 0;
}
