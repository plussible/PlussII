#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.corr_with(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
