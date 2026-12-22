#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto stamps = Shelf(pluss::make_timeline({
      "2024-01-01T09:10:00Z",
      "2024-02-01T11:00:00Z",
      "2024-03-05T15:30:00Z",
  }));

  auto out = Shelf(stamps.as_timeline().year());
  std::cout << out; std::cout << "\n";
  return 0;
}
