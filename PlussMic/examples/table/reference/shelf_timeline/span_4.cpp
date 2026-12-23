#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto self2 = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  auto out4 = self2.tl().span(pluss::make_timeline({"2024-02-01T00:00:00Z"}), TimeUnit::Days);
  std::cout << out4; std::cout << "\n";
  return 0;
}
