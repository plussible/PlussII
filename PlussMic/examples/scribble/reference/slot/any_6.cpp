#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({true, "pear", false, pluss::series::null});
  std::cout << "any: " << mixed.any(true, pluss::scribble::Policy::series_only).to_int() << "\n";
  try {
    std::cout << "any: " << mixed.any().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
