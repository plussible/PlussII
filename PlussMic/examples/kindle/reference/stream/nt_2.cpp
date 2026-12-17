#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().length().to_string() << "\n";
  std::cout << data.nt().starts("f").to_string() << "\n";
  return 0;
}
