#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({2.5, "text", 7.0});
  const auto out = mixed.clip(0.0, 5.0, pluss::scribble::Policy::series_only);
  std::cout << out.slice(0, 1).value().to_dbl() << " " << out.slice(1, 2).value().to_str() << " " << out.slice(2, 3).value().to_dbl() << "\n";
  return 0;
}
