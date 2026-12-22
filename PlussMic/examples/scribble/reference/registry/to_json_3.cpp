#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  std::cout << data.to_json() << "\n";
  return 0;
}
