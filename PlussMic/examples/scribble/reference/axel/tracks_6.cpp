#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tracks({"score"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
