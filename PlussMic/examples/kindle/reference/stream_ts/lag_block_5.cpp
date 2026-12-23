#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a", "b"}));
  try {
    std::cout << data.ts().lag_block({1}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag_block: " << e.message() << "\n";
  }
  return 0;
}
