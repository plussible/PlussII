#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.drop({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
