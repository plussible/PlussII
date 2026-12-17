#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, pluss::series::null});
  for (const auto& [kind, count] : data.type_counts()) std::cout << kind << " " << count << "\n";
  return 0;
}
