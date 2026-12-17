#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.map([](const Stream& all) { return all.nt().upper(); }).to_string() << "\n";
  return 0;
}
