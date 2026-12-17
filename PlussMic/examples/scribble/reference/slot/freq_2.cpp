#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  pluss::kindle::FreqOptions options;
  options.top = 2;
  std::cout << data.freq(options) << "\n";
  return 0;
}
