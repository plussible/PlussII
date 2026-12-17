#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.to_shelf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_shelf: " << e.message() << "\n";
  }
  return 0;
}
