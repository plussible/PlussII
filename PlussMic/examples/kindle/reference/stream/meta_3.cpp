#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  for (const auto& [key, value] : data.meta()) std::cout << key << " = " << value << "\n";
  return 0;
}
