#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream();
  try {
    data.drop_meta("unit");
  } catch (const pluss::Error& e) {
    std::cout << "drop_meta: " << e.message() << "\n";
  }
  return 0;
}
