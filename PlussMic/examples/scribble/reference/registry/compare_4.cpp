#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto more = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << people.compare(more) << "\n";
  return 0;
}
