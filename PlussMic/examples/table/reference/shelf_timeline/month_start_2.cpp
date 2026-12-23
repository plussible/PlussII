#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-06T14:00:00Z",
      "2023-03-01T00:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().month_start();
  } catch (const pluss::Error& e) {
    std::cout << "month_start: " << e.message() << "\n";
  }
  return 0;
}
