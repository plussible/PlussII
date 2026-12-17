#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  try {
    std::cout << data.as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
