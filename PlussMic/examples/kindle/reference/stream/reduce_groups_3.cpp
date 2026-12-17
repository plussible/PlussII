#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Std).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Var, false).to_string() << "\n";
  return 0;
}
