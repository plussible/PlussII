#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "kurtosis: " << mixed.kurtosis(3, pluss::scribble::Policy::series_only).is_null() << "\n";
  try {
    std::cout << "kurtosis: " << mixed.kurtosis(3).is_null() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
