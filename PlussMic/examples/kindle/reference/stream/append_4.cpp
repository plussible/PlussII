#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"fig", "apple", "fig"}));
  try {
    std::cout << data.append(words).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "append: " << e.message() << "\n";
  }
  return 0;
}
