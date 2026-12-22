#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  Registry data;
  try {
    data.map_([](const Slot& s) { return s; });
  } catch (const pluss::Error& e) {
    std::cout << "map_: " << e.message() << "\n";
  }
  return 0;
}
