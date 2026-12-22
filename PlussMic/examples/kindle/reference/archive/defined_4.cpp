#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  if (data.defined()) {
    std::cout << data.depth() << "\n";
  } else {
    std::cout << "no value\n";
  }
  return 0;
}
