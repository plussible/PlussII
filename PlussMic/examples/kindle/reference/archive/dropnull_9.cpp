#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.dropnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
