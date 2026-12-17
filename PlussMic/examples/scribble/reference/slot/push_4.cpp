#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  try {
    data.push(pluss::scribble::SlotValue());
  } catch (const pluss::Error& e) {
    std::cout << "push: " << e.message() << "\n";
  }
  return 0;
}
