#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream tagged;
  try {
    tagged.with_meta_("unit", "kg");
  } catch (const pluss::Error& e) {
    std::cout << "with_meta_: " << e.message() << "\n";
  }
  return 0;
}
