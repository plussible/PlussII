#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  frame.title_("first");
  frame.title_("second");
  std::cout << frame.title() << "\n";
  return 0;
}
