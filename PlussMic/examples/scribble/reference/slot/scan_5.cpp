#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << mixed.scan(pluss::table::ScanStatistic::Sum, true, pluss::scribble::Policy::series_only);
  try {
    std::cout << mixed.scan(pluss::table::ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
