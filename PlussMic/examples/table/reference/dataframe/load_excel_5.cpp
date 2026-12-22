#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto frame = DataFrame::load_excel("missing.xlsx");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
