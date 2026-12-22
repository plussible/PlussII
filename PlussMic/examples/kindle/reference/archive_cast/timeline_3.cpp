#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"31/01/2024"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline() << "\n";
  return 0;
}
