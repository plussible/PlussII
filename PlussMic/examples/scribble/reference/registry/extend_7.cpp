#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto left = Registry({{"v", Slot(pluss::make_series({1.0, 2.0}))}}).labels().set(pluss::make_note({"a", "b"}));
  const auto right = Registry({{"v", Slot(pluss::make_series({3.0, 4.0}))}}).labels().set(pluss::make_note({"b", "c"}));
  std::cout << left.extend(right) << "\n";
  return 0;
}
