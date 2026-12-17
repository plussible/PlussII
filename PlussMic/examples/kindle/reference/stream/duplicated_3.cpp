#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto marks = data.duplicated();
  std::cout << data.filter(marks.as_series().logical_not()).to_string() << "\n";
  return 0;
}
