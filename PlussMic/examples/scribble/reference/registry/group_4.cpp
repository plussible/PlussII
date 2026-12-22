#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.group().by("a").count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
