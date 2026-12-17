#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({"fig", 2.0, "fig", 2.0, "pear"});
  std::cout << mixed.mode(true, pluss::scribble::Policy::note_only);
  try {
    std::cout << mixed.mode();
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
