#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has_meta: " << e.message() << "\n";
  }
  return 0;
}
