#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << "keep first\n" << data.duplicated(true, false).to_string() << "\n";
  std::cout << "keep last\n" << data.duplicated(false, true).to_string() << "\n";
  std::cout << "keep neither\n" << data.duplicated(false, false).to_string() << "\n";
  return 0;
}
