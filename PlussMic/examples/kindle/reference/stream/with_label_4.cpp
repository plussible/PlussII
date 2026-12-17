#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    data.with_label(pluss::table::Shelf(pluss::make_note({"a"})));
  } catch (const pluss::Error& e) {
    std::cout << "with_label: " << e.message() << "\n";
  }
  return 0;
}
