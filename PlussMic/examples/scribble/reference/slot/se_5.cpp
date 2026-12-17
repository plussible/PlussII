#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << "se: " << mixed.se(pluss::table::ErrorTarget::Mean, pluss::table::StatisticOptions{}, pluss::scribble::Policy::series_only).to_dbl() << "\n";
  try {
    std::cout << "se: " << mixed.se(pluss::table::ErrorTarget::Mean, pluss::table::StatisticOptions{}).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
