#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream tagged;
  try {
    tagged.with_meta("unit", "kg");
  } catch (const pluss::Error& e) {
    std::cout << "with_meta: " << e.message() << "\n";
  }
  return 0;
}
