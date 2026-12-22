#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto dates = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z",
      "2024-01-02T00:00:00Z",
      "2024-01-03T00:00:00Z",
  }));

  auto out = dates.between("2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", true);
  std::cout << out; std::cout << "\n";
  return 0;
}
