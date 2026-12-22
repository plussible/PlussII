#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    for (const auto& name : data) std::cout << name << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "begin: " << e.message() << "\n";
  }
  return 0;
}
