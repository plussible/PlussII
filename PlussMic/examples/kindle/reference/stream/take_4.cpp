#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const std::vector<std::int64_t> positions{9};
  try {
    std::cout << data.take(positions).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
