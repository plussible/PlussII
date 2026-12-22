#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto flags = pluss::make_series({true});
    std::cout << data.where(flags) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "where: " << e.message() << "\n";
  }
  return 0;
}
