#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().triplot().save_svg("tri.svg");
    std::cout << "saved tri.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "tri: " << e.message() << "\n";
  }
  return 0;
}
