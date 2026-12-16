#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "3", "fig"}));
  std::cout << data.eq(3.0).to_string() << "\n";
  return 0;
}
