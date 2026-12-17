#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed_flags = Slot(pluss::make_series({true, false, true}));
  const auto yes = Slot(pluss::make_series({true, true}));
  const auto no = Slot(pluss::make_series({false, false}));
  std::cout << "mixed: " << mixed_flags.all().to_int() << "\n";
  std::cout << "all true: " << yes.all().to_int() << "\n";
  std::cout << "all false: " << no.all().to_int() << "\n";
  return 0;
}
