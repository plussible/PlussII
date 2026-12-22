#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().month_start().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "month_start: " << e.message() << "\n";
  }
  return 0;
}
