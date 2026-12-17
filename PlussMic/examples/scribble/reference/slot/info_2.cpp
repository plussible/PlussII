#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::ostringstream report;
  data.info(report);
  std::cout << report.str();
  return 0;
}
