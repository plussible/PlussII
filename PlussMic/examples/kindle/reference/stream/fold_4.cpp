#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    const auto two = data.fold([](const Stream& x) { return x.head(2); });
    std::cout << two.to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
