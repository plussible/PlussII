#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto copy = data.copy();
  } catch (const pluss::Error& e) {
    std::cout << "copy: " << e.message() << "\n";
  }
  return 0;
}
