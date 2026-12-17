#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.lbl().has() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lbl: " << e.message() << "\n";
  }
  return 0;
}
