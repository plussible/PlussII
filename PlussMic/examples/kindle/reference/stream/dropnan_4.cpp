#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.dropnan().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
