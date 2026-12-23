#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().partition("-") << "\n";
  return 0;
}
