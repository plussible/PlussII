#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  auto twin = frame.copy();
  twin.rename_("a", "alpha");
  std::cout << twin << "\n";
  std::cout << frame << "\n";
  return 0;
}
