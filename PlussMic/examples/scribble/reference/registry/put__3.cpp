#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.tracks("score").lt(2.0);
  std::cout << data.put_("score", low, 0.0).put_("score", data.tracks("score").ge(2.0), 9.0) << "\n";
  return 0;
}
