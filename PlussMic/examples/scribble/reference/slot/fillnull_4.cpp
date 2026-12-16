#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  std::cout << spans.fillnull(pluss::make_duration({"PT9H"})).tabelize().to_string() << "\n";
  return 0;
}
