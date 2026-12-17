#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto marks = data.duplicated();
  std::cout << data.filter(marks.as_series().logical_not()) << "\n";
  return 0;
}
