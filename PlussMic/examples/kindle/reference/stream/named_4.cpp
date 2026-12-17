#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.named() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "named: " << e.message() << "\n";
  }
  return 0;
}
