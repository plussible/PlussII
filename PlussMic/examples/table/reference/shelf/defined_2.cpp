#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto empty_handle = Shelf();
  auto out2 = empty_handle.defined();
  std::cout << std::boolalpha << out2;
  return 0;
}
