#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream();
  try {
    data.clear_label();
  } catch (const pluss::Error& e) {
    std::cout << "clear_label: " << e.message() << "\n";
  }
  return 0;
}
