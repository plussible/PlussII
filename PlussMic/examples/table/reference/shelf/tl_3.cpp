#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto dates = Shelf(pluss::make_timeline({
      "2024-01-15T00:00:00Z",
      "2024-06-30T00:00:00Z",
      "2024-12-25T00:00:00Z",
  }));
  Shelf bad;
  try {
    auto years = bad.tl().year();
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
