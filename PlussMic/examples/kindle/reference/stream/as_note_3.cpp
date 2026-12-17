#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "pear"}), pluss::make_series({true, false}));
  std::cout << data.as_note() << "\n";
  std::cout << data.notnull().to_string() << "\n";
  return 0;
}
