#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  pluss::kindle::FreqOptions options;
  options.top = 2;
  std::cout << data.freq(options).to_string() << "\n";
  return 0;
}
