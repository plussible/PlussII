#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-03-01T00:00:00Z", "2024-03-02T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_start().registry(0) << "\n";
  return 0;
}
