#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.cummin() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cummin: " << e.message() << "\n";
  }
  return 0;
}
