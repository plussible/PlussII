#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"cat and cat", "Cat there", "no match"}));
  Shelf bad;
  try {
    auto out = bad.nt().replace("cat", "dog");
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
