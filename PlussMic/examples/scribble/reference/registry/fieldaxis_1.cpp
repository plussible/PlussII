#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"user_id", Slot(pluss::make_series({1.0}))},
      {"score", Slot(pluss::make_series({2.0}))},
  });
  const auto picked = data.fieldaxis().prefix("user");
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
