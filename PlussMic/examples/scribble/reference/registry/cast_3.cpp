#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1"}))},
      {"b", Slot(pluss::make_note({"2"}))},
  });
  std::cout << data.tracks({"a"}).cast().series() << "\n";
  return 0;
}
