#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.labels().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "labels: " << e.message() << "\n";
  }
  return 0;
}
