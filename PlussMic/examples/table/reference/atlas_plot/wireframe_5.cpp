#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().wireframe("a").save_svg("wire.svg");
    std::cout << "saved wire.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "wire: " << e.message() << "\n";
  }
  return 0;
}
