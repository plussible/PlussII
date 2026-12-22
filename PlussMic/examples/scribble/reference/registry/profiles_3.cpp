#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.profiles().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "profiles: " << e.message() << "\n";
  }
  return 0;
}
