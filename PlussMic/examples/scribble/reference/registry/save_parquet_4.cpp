#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_parquet("registry_none.parquet");
  } catch (const pluss::Error& e) {
    std::cout << "save_parquet: " << e.message() << "\n";
  }
  return 0;
}
