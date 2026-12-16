#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  std::cout << spans.fillnull(pluss::make_duration({"PT9H"})).to_string() << "\n";
  return 0;
}
