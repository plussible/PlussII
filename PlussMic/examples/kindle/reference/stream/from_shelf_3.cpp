#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_note({"fig"}));
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
