#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  std::cout << grouped; std::cout << "\n";

  for (const auto& name : grouped.labels().names()) {
    std::cout << name << " ";
  }
  auto renamed = grouped.labels().rename({{"region", "area"}});
  std::cout << renamed; std::cout << "\n";

  for (const auto& name : renamed.labels().names()) {
    std::cout << name << " ";
  }
  return 0;
}
