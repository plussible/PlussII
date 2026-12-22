#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  pluss::table::DataFrame::SplitOptions options;
  options.shuffle = true;
  options.random_state = 3;
  const auto [first, second] = data.split(0.25, options);
  std::cout << first << "\n" << second << "\n";
  return 0;
}
