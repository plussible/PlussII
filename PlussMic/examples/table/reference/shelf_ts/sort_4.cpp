#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto axis = Shelf(pluss::make_timeline({"2024-12-25T00:00:00Z", "2024-03-14T09:30:00Z", "2024-06-01T00:00:00Z"}));
  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));
  Shelf bad;
  try {
    std::cout << bad.ts().sort(axis);
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
