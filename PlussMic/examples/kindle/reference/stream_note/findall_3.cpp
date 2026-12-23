#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a1b22c333", "x9"}));
  std::cout << data.nt().findall("[0-9]+", {.regex = true, .limit = 2}) << "\n";
  return 0;
}
