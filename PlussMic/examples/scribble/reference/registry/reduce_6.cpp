#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.reduce({"sum"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
