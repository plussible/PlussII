#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "numbers: " << mixed.count(true, pluss::scribble::Policy::series_only).to_int() << "\n";
  std::cout << "text: " << mixed.count(true, pluss::scribble::Policy::note_only).to_int() << "\n";
  try {
    std::cout << "count: " << mixed.count().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
