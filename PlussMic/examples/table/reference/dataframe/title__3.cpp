#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  DataFrame bad;
  try {
    bad.title_("first");
  } catch (const pluss::Error& e) {
    std::cout << "title_: " << e.message() << "\n";
  }
  return 0;
}
