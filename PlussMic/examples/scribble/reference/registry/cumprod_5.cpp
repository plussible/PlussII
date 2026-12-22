#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.cumprod() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumprod: " << e.message() << "\n";
  }
  return 0;
}
