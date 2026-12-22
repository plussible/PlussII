#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_json("registry_none.json");
  } catch (const pluss::Error& e) {
    std::cout << "save_json: " << e.message() << "\n";
  }
  return 0;
}
