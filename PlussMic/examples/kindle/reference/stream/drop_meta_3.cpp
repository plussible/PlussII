#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  const auto bare = data.drop_meta("unit");
  std::cout << std::boolalpha << data.has_meta("unit") << " " << bare.has_meta("unit") << "\n";
  return 0;
}
