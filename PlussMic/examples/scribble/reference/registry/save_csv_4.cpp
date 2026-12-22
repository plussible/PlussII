#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_csv("registry_none.csv");
  } catch (const pluss::Error& e) {
    std::cout << "save_csv: " << e.message() << "\n";
  }
  return 0;
}
