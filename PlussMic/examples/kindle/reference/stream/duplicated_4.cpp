#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.duplicated().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
