#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.as_timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_timeline: " << e.message() << "\n";
  }
  return 0;
}
