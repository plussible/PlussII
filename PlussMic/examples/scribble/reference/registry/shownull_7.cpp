#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.shownull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shownull: " << e.message() << "\n";
  }
  return 0;
}
