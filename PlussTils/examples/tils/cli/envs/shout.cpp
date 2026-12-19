#include <iostream>

int main() {
#ifdef LOUD
  std::cout << "LOUD" << std::endl;
#else
  std::cout << "quiet" << std::endl;
#endif
}
