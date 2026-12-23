#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a1b22", "c333", "none"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
