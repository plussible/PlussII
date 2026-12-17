#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_timeline: " << e.message() << "\n";
  }
  return 0;
}
