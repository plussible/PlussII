#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto empty_handle = DataFrame();
  auto out_empty = empty_handle.defined();
  std::cout << std::boolalpha << out_empty;
  return 0;
}
