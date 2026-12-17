#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
