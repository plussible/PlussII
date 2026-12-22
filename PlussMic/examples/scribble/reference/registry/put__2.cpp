#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.tracks("score").lt(2.0);
  data.put_("score", low, Slot(pluss::make_series({7.0, 7.0, 7.0})));
  std::cout << data << "\n";
  return 0;
}
