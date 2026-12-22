#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    (void)none.bucketize({0.0, 5.0, 10.0, 15.0});
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
