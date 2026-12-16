#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  times.fillnull_(pluss::make_timeline({"2000-01-01"}));
  spans.fillnull_(pluss::make_duration({"PT9H"}));
  std::cout << times.to_string() << "\n";
  std::cout << spans.to_string() << "\n";
  return 0;
}
