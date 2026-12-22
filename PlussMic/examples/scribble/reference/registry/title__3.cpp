#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.title_("x");
  } catch (const pluss::Error& e) {
    std::cout << "title_: " << e.message() << "\n";
  }
  return 0;
}
