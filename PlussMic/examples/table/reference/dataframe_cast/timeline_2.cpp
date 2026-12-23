#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"14/03/2024", "25/12/2024"}))}});
  ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << df.cast(options).timeline() << "\n";
  return 0;
}
