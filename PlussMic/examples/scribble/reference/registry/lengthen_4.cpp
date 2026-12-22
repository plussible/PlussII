#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto numbered = data.lengthen({}, {}, "feature", "value", true);
  const auto plain = data.lengthen({}, {}, "feature", "value", false);
  std::cout << numbered.labels().has() << " " << plain.labels().has() << "\n";
  return 0;
}
