#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << data.percentiles({1.5});
  } catch (const pluss::Error& e) {
    std::cout << "point: " << e.message() << "\n";
  }
  try {
    std::cout << data.percentiles({});
  } catch (const pluss::Error& e) {
    std::cout << "no points: " << e.message() << "\n";
  }
  try {
    std::cout << words.percentiles();
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
