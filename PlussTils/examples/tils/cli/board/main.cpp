#include <cstdlib>
#include <iostream>

#ifndef BOARD
#define BOARD 0
#endif

int main() {
  const char* probe = std::getenv("PROBE");
  std::cout << "board " << BOARD << ", probe " << (probe ? probe : "none") << std::endl;
}
