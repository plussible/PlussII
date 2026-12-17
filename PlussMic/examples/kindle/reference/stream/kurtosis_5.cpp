#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "kurtosis: " << nothing.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
