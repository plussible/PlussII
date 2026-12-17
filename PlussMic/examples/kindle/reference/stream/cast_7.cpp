#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"7"}));
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, pluss::table::ShelfCastOptions{}).to_string() << "\n";
  return 0;
}
