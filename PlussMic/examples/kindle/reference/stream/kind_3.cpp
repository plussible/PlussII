#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Note) << "\n";
  return 0;
}
