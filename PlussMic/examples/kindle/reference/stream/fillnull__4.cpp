#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    data.fillnull_("none");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  std::cout << data.to_string() << "\n";
  return 0;
}
