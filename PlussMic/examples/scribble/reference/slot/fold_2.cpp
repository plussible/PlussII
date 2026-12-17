#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto reversed = data.fold([](const Slot& x) { return x.sort(false); }, pluss::table::ResultShape::Preserve);
  std::cout << "Preserve\n" << reversed << "\n";
  const auto two = data.fold([](const Slot& x) { return x.head(2); }, pluss::table::ResultShape::Expand);
  std::cout << "Expand\n" << two << "\n";
  const auto three = data.fold([](const Slot& x) { return x.head(3); }, pluss::table::ResultShape::Infer);
  std::cout << "Infer\n" << three << "\n";
  return 0;
}
