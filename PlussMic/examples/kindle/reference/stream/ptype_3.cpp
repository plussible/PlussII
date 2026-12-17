#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.ptype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptype: " << e.message() << "\n";
  }
  return 0;
}
