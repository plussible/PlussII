#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::duration::nanos({1000000000, 60000000000}, {2}));
  std::cout << data.as_duration() << "\n";
  return 0;
}
