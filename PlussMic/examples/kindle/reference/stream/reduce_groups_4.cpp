#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  try {
    std::cout << data.reduce_groups({0, 1}, 0, {0, 1}, pluss::kindle::GroupReduce::Sum).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce_groups: " << e.message() << "\n";
  }
  return 0;
}
