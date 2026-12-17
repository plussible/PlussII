#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label(pluss::table::Shelf(pluss::make_note({"a", "b"}))).to_string() << "\n";
  return 0;
}
