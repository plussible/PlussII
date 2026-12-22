#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().surface("a").save_svg("surface.svg");
    std::cout << "saved surface.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "surface: " << e.message() << "\n";
  }
  return 0;
}
