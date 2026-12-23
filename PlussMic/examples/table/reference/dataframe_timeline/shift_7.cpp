#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:00:00Z",
            "2024-02-29T09:00:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().shift(1, "months");
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
