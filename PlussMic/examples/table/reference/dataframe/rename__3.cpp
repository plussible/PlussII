#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  DataFrame bad;
  try {
    bad.rename_("a", "alpha");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
