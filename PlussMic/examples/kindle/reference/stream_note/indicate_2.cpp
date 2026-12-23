#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"red,blue", "blue", "green,red"}));
  std::cout << data.nt().indicate(",") << "\n";
  return 0;
}
