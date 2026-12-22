#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const std::vector<std::int64_t> picks = {0};
    std::cout << data.take(picks) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
