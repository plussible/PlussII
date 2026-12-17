#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn none;
  try {
    std::cout << data.bounded(none).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bounded: " << e.message() << "\n";
  }
  return 0;
}
