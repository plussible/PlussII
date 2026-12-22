#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fold([](const Registry& all) { return all.tracks("score"); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
