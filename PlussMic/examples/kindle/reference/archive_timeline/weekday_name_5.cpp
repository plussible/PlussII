#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().weekday_name() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekday_name: " << e.message() << "\n";
  }
  return 0;
}
