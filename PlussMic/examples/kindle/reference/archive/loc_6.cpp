#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.loc("tue") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "loc: " << e.message() << "\n";
  }
  return 0;
}
