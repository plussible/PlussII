#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << std::boolalpha << data.has_meta("unit") << " " << data.has_meta("source") << "\n";
  return 0;
}
