#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-02-29T00:00:00Z", "2023-02-28T00:00:00Z", "2023-02-27T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end().registry(0) << "\n";
  return 0;
}
