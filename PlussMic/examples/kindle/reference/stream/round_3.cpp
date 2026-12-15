#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1234.5678, 2.5, 3.5}));
  std::cout << "to hundreds:\n" << data.round(-2).to_string() << "\nwhole numbers:\n" << data.round().to_string() << "\n";
  return 0;
}
