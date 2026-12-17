#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)", {"item", "count"}) << "\n";
  return 0;
}
