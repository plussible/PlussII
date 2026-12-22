#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto empty_handle = Shelf();
  try {
    auto bad = empty_handle.size();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
