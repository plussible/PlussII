#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  try {
    std::cout << data.label().intersect(Stream(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "intersect: " << e.message() << "\n";
  }
  return 0;
}
