#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  data.drop_meta_("source");
  std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  return 0;
}
