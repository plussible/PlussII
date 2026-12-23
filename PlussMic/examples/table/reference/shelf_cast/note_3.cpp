#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stamps = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << stamps.cast().note();
  return 0;
}
