#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_parquet("missing.parquet") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_parquet: " << e.message() << "\n";
  }
  return 0;
}
