#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.unname().named() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unname: " << e.message() << "\n";
  }
  return 0;
}
