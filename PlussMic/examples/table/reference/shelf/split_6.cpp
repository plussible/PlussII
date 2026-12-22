#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo", "z"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.split("/", 1);
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
