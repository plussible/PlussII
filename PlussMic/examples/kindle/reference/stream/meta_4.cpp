#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.meta("unit").value_or("none") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "meta: " << e.message() << "\n";
  }
  return 0;
}
