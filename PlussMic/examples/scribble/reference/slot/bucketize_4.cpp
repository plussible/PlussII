#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bucketize({2.0, 1.0}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
