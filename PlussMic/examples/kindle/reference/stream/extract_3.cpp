#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig=3", "none"}));
  std::cout << data.extract("=([0-9]+)", {"count"}).to_string() << "\n";
  return 0;
}
