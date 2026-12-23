#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto out = Shelf(pluss::make_series({1.5, 2.5})).cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  ShelfCastOptions with_format;
  with_format.format = "%S";
  try {
    auto out = Shelf(pluss::make_note({"1"})).cast(with_format).duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
