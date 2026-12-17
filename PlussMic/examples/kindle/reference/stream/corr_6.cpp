#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "corr: " << nothing.corr(nothing) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
