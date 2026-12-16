#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto spans = Slot(pluss::make_duration({"PT1H", "PT2H", "PT1H"}));
  std::cout << spans.replace(pluss::make_duration({"PT1H"}), pluss::make_duration({"PT5H"})).tabelize().to_string() << "\n";
  return 0;
}
