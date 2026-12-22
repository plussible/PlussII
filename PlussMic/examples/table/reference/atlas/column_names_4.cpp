#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.column_names().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "column_names: " << e.message() << "\n";
  }
  return 0;
}
