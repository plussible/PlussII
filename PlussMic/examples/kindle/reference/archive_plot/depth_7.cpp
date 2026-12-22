#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().depth("a").save_svg("depth.svg");
    std::cout << "saved depth.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
