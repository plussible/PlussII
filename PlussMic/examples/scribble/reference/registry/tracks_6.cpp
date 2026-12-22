#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tracks("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
