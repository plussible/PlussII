#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "west", "east", "east"}))},
       {"city",   Shelf(pluss::make_note({"SF", "LA", "NYC", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({40.0, 30.0, 20.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  std::cout << grouped; std::cout << "\n";

  for (const auto& name : grouped.labels().names()) {
    std::cout << name << " ";
  }
  auto renamed = grouped.labels().names({"area", "town"});
  std::cout << renamed; std::cout << "\n";

  for (const auto& name : renamed.labels().names()) {
    std::cout << name << " ";
  }
  return 0;
}
