#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  std::cout << data.dropinvalid().to_string() << "\n";
  return 0;
}
