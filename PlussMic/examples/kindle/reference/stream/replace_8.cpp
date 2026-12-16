#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT1H"}));
  std::cout << spans.replace(pluss::make_duration({"PT1H"}), pluss::make_duration({"PT5H"})).to_string() << "\n";
  return 0;
}
