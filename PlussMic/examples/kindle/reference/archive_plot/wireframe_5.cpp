#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().wireframe("a").save_svg("wire.svg");
    std::cout << "saved wire.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "wire: " << e.message() << "\n";
  }
  return 0;
}
