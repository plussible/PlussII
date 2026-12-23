#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  try {
    std::cout << data.ts().rolling_block(std::vector<std::int64_t>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling_block: " << e.message() << "\n";
  }
  return 0;
}
