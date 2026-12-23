#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({"a-b", 1.0});
  try {
    std::cout << data.nt().indicate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
