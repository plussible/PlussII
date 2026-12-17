#include <iostream>

#ifndef HAS_OPTIONAL
#define HAS_OPTIONAL 0
#endif

int main() { std::cout << "optional " << HAS_OPTIONAL << ", turbo " << HAS_TURBO << std::endl; }
