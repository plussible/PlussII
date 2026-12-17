#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot::mix({1.0, "a", 2.0, 3.0, 4.0});
  const auto y = Slot::mix({2.0, "b", 4.0, 5.0, 4.0});
  std::cout << "corr: " << x.corr(y, pluss::table::ShelfCorrMethod::Pearson, pluss::scribble::Policy::series_only) << "\n";
  try {
    std::cout << "corr: " << x.corr(y) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
