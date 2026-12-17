#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto none = data.head(0);
  std::cout << none.shape().first << " x " << none.shape().second << "\n";
  return 0;
}
