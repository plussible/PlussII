#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot::mix({true, "x", false});
  const auto b = Slot::mix({true, "y", true});
  std::cout << a.rxor(b, pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
