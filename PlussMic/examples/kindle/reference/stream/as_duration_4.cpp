#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.as_duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_duration: " << e.message() << "\n";
  }
  return 0;
}
