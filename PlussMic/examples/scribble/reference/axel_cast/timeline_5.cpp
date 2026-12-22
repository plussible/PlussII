#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.cast().timeline().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
