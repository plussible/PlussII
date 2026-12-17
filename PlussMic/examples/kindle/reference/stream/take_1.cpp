#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const std::vector<std::int64_t> positions{4, 0, 0};
  std::cout << data.take(positions).to_string() << "\n";
  return 0;
}
