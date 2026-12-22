#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_streams("missing_folder") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_streams: " << e.message() << "\n";
  }
  return 0;
}
