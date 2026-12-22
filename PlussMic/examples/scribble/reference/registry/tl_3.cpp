#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"when", Slot(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().weekday_name() << "\n";
  return 0;
}
