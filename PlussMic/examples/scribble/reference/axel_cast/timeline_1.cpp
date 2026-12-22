#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"2024-01-31T09:15:30Z", "2024-02-29T00:00:00Z"}))}}),
  });
  std::cout << data.cast().timeline().registry(0) << "\n";
  return 0;
}
