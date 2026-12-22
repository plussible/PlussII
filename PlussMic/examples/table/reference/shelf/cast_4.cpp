#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto bad_dates = Shelf(pluss::make_note({"2024-01-01T00:00:00Z", "not a date"}));
  try {
    auto out = bad_dates.cast().timeline();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions null_on_invalid;
  null_on_invalid.invalid = ParseInvalid::Null;
  auto out2 = bad_dates.cast(null_on_invalid).timeline();
  std::cout << out2; std::cout << "\n";
  return 0;
}
