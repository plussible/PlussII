#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.window(0, pluss::table::ShelfWindowOp::RollingSum).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "window: " << e.message() << "\n";
  }
  return 0;
}
