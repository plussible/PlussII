#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream();
  try {
    data.clear_label_();
  } catch (const pluss::Error& e) {
    std::cout << "clear_label_: " << e.message() << "\n";
  }
  return 0;
}
