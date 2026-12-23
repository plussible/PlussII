#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfCastOptions options;
  options.invalid = ParseInvalid::Null;

  auto messy = DataFrame({{"txt", Shelf(pluss::make_note({"2000000000", "soon"}))}});

  std::cout << messy.cast(options).duration();
  return 0;
}
