#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_excel("registry_none.xlsx");
  } catch (const pluss::Error& e) {
    std::cout << "save_excel: " << e.message() << "\n";
  }
  return 0;
}
