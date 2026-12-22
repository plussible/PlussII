#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::from_json("not json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_json: " << e.message() << "\n";
  }
  return 0;
}
