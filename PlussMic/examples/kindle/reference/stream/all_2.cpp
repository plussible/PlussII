#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "any or all above 0: " << data.gt(0.0).all().to_int() << "\n";
  std::cout << "any or all above 4: " << data.gt(4.0).all().to_int() << "\n";
  return 0;
}
