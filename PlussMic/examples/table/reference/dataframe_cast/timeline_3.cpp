#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"2024-03-14", "not a date"}))}});
  ShelfCastOptions options;
  options.invalid = ParseInvalid::Null;
  std::cout << df.cast(options).timeline() << "\n";
  return 0;
}
