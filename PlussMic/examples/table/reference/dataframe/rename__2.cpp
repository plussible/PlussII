#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  frame.rename_("a", "alpha");
  frame.rename_("alpha", "first");
  std::cout << frame << "\n";
  return 0;
}
