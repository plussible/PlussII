#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto frame = DataFrame::load_csv("missing.csv");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
