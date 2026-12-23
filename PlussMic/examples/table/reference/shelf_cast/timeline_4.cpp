#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"2024-01-01T00:00:00Z", "not a date"}));

  try {
    auto out = messy.cast().timeline();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions null_on_invalid;
  null_on_invalid.invalid = ParseInvalid::Null;
  std::cout << messy.cast(null_on_invalid).timeline();
  return 0;
}
