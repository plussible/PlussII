#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});

  auto via_shelf = self.tl().span(Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"})), TimeUnit::Days);
  std::cout << via_shelf; std::cout << "\n";

  auto via_timeline = self.tl().span(pluss::make_timeline({"2024-02-01T00:00:00Z"}), TimeUnit::Days);
  std::cout << via_timeline; std::cout << "\n";
  return 0;
}
