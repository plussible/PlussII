#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    data.show();
  } catch (const pluss::Error& e) {
    std::cout << "show: " << e.message() << "\n";
  }
  return 0;
}
