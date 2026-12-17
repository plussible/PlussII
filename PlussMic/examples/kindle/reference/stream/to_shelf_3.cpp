#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << data.to_shelf().to_string() << "\n";
  return 0;
}
