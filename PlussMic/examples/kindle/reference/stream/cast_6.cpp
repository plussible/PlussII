#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"7"}));
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, pluss::ScalarType::Int64).to_string() << "\n";
  return 0;
}
