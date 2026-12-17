#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Timeline) << "\n";
  const auto spans = Stream(pluss::duration::nanos({5}, {1}));
  std::cout << std::boolalpha << (spans.kind() == pluss::kindle::StreamKind::Duration) << "\n";
  return 0;
}
