#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "numbers: " << mixed.max(pluss::scribble::Policy::series_only).to_dbl() << "\n";
  std::cout << "text: " << mixed.max(pluss::scribble::Policy::note_only).to_str() << "\n";
  try {
    std::cout << "max: " << mixed.max().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
