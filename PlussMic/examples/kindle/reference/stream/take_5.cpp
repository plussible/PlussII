#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  const std::vector<std::int64_t> positions{0};
  try {
    std::cout << data.take(positions).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
