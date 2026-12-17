#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.kindelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
