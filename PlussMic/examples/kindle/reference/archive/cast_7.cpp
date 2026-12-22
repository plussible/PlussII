#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.cast(pluss::table::ShelfCastTarget::Note) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
