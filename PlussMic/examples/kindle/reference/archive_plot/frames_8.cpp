#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().frames({0}, "a").save_svg("frames.svg");
    std::cout << "saved frames.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
