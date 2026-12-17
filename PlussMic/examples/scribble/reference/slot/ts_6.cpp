#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.ts().rolling(0, pluss::table::WindowStatistic::Mean) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
