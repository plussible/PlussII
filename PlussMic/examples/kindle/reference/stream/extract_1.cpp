#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)").to_string() << "\n";
  return 0;
}
