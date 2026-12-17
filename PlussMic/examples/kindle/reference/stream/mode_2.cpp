#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"fig", "pear", "fig"}));
  const auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT2H"}));
  std::cout << words.mode().to_string() << "\n";
  std::cout << spans.mode().to_string() << "\n";
  return 0;
}
