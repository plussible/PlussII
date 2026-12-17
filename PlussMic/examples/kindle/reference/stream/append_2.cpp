#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  const auto joined = data.append(more);
  std::cout << data.size() << " " << more.size() << " " << joined.size() << "\n";
  return 0;
}
