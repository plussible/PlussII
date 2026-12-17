#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.scan(pluss::table::ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
