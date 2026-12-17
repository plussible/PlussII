#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << data.drop_meta_("unit").size() << "\n";
  return 0;
}
