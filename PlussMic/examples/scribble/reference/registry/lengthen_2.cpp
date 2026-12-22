#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"id", Slot(pluss::make_note({"a", "b"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}, {"x"}, "var", "val") << "\n";
  return 0;
}
