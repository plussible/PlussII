#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << data.percentiles({1.5}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "point: " << e.message() << "\n";
  }
  try {
    std::cout << data.percentiles({}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "no points: " << e.message() << "\n";
  }
  try {
    std::cout << words.percentiles().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
