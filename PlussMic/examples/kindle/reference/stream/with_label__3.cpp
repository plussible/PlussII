#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label_(pluss::table::Shelf(pluss::make_note({"a", "b"}))).head(1).to_string() << "\n";
  return 0;
}
