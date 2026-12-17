#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "se: " << data.se(pluss::table::ErrorTarget::Median).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  try {
    std::cout << "se: " << words.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
