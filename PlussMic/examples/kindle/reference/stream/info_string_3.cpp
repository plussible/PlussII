#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.info_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "info_string: " << e.message() << "\n";
  }
  return 0;
}
