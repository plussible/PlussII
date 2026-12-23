#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  Shelf bad;
  try {
    auto out = bad.nt().split("/");
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
