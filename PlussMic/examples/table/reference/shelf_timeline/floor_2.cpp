#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ts = Shelf(pluss::make_timeline({"2024-01-15T03:00:00Z"}));
  auto local = ts.tl().tz("America/New_York");
  std::cout << local; std::cout << "\n";

  auto out2 = local.tl().floor("D");
  std::cout << out2; std::cout << "\n";
  return 0;
}
