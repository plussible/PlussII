#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Slot other;
  try {
    std::cout << data.append(other) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "append: " << e.message() << "\n";
  }
  return 0;
}
