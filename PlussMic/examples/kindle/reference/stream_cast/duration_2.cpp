#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"1000000000", "-5"}));
  std::cout << data.cast().duration().to_string() << "\n";
  return 0;
}
