#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().split("-", -1, "piece") << "\n";
  return 0;
}
