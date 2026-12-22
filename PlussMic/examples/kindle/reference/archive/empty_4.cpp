#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << std::boolalpha << (data.empty()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
