#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}}),
  },
      Slot(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z"})));
  std::cout << data.loc(pluss::make_timeline({"2024-02-01T00:00:00Z"})) << "\n";
  return 0;
}
