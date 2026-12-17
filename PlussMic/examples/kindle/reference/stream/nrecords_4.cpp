#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.nrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nrecords: " << e.message() << "\n";
  }
  return 0;
}
