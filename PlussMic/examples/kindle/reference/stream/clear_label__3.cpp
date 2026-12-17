#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0}));
  data.clear_label_();
  std::cout << std::boolalpha << data.has_label() << "\n";
  return 0;
}
