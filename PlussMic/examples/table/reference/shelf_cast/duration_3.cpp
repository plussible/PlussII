#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"1500000000", "soon"}));

  try {
    auto out = messy.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions null_on_invalid;
  null_on_invalid.invalid = ParseInvalid::Null;
  std::cout << messy.cast(null_on_invalid).duration();
  return 0;
}
