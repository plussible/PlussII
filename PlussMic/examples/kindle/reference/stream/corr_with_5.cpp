#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "corr: " << words.corr_with(words).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "corr: " << x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 0).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "min_count: " << e.message() << "\n";
  }
  return 0;
}
