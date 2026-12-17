#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto reversed = data.fold([](const Stream& x) { return x.sort(false); }, pluss::table::ResultShape::Preserve);
  std::cout << "Preserve\n" << reversed.to_string() << "\n";
  const auto two = data.fold([](const Stream& x) { return x.head(2); }, pluss::table::ResultShape::Expand);
  std::cout << "Expand\n" << two.to_string() << "\n";
  const auto three = data.fold([](const Stream& x) { return x.head(3); }, pluss::table::ResultShape::Infer);
  std::cout << "Infer\n" << three.to_string() << "\n";
  return 0;
}
