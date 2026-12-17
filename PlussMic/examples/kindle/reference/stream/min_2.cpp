#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Stream(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  const auto spans = Stream(pluss::make_duration({"PT3H", "PT1H", "PT2H"}));
  std::cout << "text: " << words.min().to_str() << "\n";
  std::cout << "time: " << times.min().to_str() << "\n";
  std::cout << "duration: " << spans.min().to_str() << "\n";
  return 0;
}
