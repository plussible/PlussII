#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
