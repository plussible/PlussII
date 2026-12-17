#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  if (data.has_meta("unit")) std::cout << *data.meta("unit") << "\n";
  return 0;
}
