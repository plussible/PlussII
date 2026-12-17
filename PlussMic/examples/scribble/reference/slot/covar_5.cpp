#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  pluss::table::StatisticOptions options;
  options.ddof = -1;
  try {
    std::cout << "covar: " << words.covar(words).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  try {
    std::cout << "covar: " << x.covar(y, options).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ddof: " << e.message() << "\n";
  }
  return 0;
}
