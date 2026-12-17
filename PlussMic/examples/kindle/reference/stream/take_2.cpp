#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  const std::vector<std::int64_t> positions{2, 0};
  std::cout << named.take(positions).to_string() << "\n";
  return 0;
}
