#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    data.display();
  } catch (const pluss::Error& e) {
    std::cout << "display: " << e.message() << "\n";
  }
  return 0;
}
