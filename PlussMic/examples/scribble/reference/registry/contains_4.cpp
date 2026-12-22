#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << std::boolalpha << data.contains("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains: " << e.message() << "\n";
  }
  return 0;
}
