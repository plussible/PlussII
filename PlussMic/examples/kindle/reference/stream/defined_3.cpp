#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.head(0);
  std::cout << std::boolalpha << none.defined() << " " << none.empty() << "\n";
  return 0;
}
