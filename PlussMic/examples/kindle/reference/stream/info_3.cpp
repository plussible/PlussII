#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.info();
  } catch (const pluss::Error& e) {
    std::cout << "info: " << e.message() << "\n";
  }
  return 0;
}
