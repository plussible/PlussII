#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf;
  try {
    std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_shelf: " << e.message() << "\n";
  }
  return 0;
}
