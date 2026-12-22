#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fillinf(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinf: " << e.message() << "\n";
  }
  return 0;
}
