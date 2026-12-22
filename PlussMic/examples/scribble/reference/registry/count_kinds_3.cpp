#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.count_kinds() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count_kinds: " << e.message() << "\n";
  }
  return 0;
}
