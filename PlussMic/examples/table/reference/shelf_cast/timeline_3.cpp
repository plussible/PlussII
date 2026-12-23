#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfCastOptions options;
  options.format = "%d/%m/%Y";

  auto text = Shelf(pluss::make_note({"31/12/2024", "01/01/2025"}));
  std::cout << text.cast(options).timeline();
  return 0;
}
