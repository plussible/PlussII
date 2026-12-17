#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto tied = Stream(pluss::make_series({2.0, 7.0, 2.0, 7.0}));
  std::cout << "with gaps: " << gaps.csmin().to_int() << "\n";
  std::cout << "tied: " << tied.csmin().to_int() << "\n";
  return 0;
}
