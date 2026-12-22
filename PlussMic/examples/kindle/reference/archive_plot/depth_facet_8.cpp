#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().depth_facet().save_svg("facet.svg");
    std::cout << "saved facet.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "facet: " << e.message() << "\n";
  }
  return 0;
}
