#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.ndistinct().to_int() << "\n";
  return 0;
}
