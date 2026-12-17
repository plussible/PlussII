#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << std::boolalpha << data.drop_meta("source").has_meta("unit") << "\n";
  return 0;
}
