#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().fmt("%Y").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fmt: " << e.message() << "\n";
  }
  return 0;
}
