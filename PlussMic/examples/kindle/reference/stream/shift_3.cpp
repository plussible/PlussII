#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.shift(0).to_string() << "\n";
  std::cout << data.shift(10).to_string() << "\n";
  return 0;
}
