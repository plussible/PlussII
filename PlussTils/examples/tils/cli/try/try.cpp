#include <iostream>
#include <shapes/area.h>

int main(int argc, char** argv) {
  std::cout << "area " << area(7) << (argc > 1 ? argv[1] : "") << std::endl;
}
