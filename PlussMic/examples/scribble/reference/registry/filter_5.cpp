#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto flags = pluss::make_series({true});
    std::cout << data.filter(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
