#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().month_end().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "month_end: " << e.message() << "\n";
  }
  return 0;
}
