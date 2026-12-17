#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({true, false}), pluss::make_series({true, false}));
  const auto none = Stream(pluss::make_series({true, false}), pluss::make_series({false, false}));
  std::cout << "with a gap: " << gaps.any().to_int() << "\n";
  std::cout << "nothing present: " << none.any().to_int() << "\n";
  return 0;
}
