#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.concat_depth(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "concat_depth: " << e.message() << "\n";
  }
  return 0;
}
