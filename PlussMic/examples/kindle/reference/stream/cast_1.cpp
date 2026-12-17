#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"1.5", "2"}));
  std::cout << data.cast().series().to_string() << "\n";
  return 0;
}
