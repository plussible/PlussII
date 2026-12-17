#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto mixed_flags = Stream(pluss::make_series({true, false, true}));
  const auto yes = Stream(pluss::make_series({true, true}));
  const auto no = Stream(pluss::make_series({false, false}));
  std::cout << "mixed: " << mixed_flags.any().to_int() << "\n";
  std::cout << "all true: " << yes.any().to_int() << "\n";
  std::cout << "all false: " << no.any().to_int() << "\n";
  return 0;
}
