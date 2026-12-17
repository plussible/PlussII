#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.value().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
