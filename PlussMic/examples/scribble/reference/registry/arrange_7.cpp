#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.arrange({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
