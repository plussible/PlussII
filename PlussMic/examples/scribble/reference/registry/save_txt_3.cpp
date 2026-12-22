#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_txt("registry_none.txt");
  } catch (const pluss::Error& e) {
    std::cout << "save_txt: " << e.message() << "\n";
  }
  return 0;
}
