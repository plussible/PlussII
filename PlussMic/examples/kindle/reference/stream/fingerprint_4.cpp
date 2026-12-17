#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << (data.fingerprint() == 0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fingerprint: " << e.message() << "\n";
  }
  return 0;
}
