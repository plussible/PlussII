#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Series) << "\n";
  const auto words = Stream(pluss::make_note({"a"}));
  std::cout << std::boolalpha << (words.kind() == pluss::kindle::StreamKind::Note) << "\n";
  return 0;
}
