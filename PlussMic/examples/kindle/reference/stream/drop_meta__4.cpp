#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream();
  try {
    data.drop_meta_("unit");
  } catch (const pluss::Error& e) {
    std::cout << "drop_meta_: " << e.message() << "\n";
  }
  return 0;
}
