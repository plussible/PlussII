#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto a = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 3.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0}))},
  });
  std::cout << a; std::cout << "\n";
  auto b = DataFrame({
      {"p", Shelf(pluss::make_series({5.0, 6.0}))},
      {"q", Shelf(pluss::make_series({7.0, 8.0}))},
  });
  std::cout << b; std::cout << "\n";
  auto product = a.matmul(b);
  std::cout << product; std::cout << "\n";
  return 0;
}
