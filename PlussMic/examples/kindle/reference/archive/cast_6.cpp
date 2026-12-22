#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"soon"}))}}),
  });
  try {
    std::cout << data.cast(pluss::table::ShelfCastTarget::Timeline) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
