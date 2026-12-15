#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << "[" << sonic::Alphabet().letters() << "]\n";
}
