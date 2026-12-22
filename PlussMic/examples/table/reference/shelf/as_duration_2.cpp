#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_duration({"PT1H", "P2D", "PT30M"}));
  const auto& durations = shelf.as_duration();
  std::cout << durations << "\n";
  return 0;
}
