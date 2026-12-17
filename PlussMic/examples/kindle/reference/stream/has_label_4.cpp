#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.has_label() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has_label: " << e.message() << "\n";
  }
  return 0;
}
