#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"fig", "pear", "fig"}));
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT2H"}));
  std::cout << words.mode();
  std::cout << spans.mode();
  return 0;
}
