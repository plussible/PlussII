#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.sum_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum_depth: " << e.message() << "\n";
  }
  return 0;
}
