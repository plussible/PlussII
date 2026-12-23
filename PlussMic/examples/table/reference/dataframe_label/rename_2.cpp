#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  auto renamed_both = grouped.labels().rename({{"region", "area"}, {"city", "town"}});

  for (const auto& name : renamed_both.labels().names()) {
    std::cout << name << " ";
  }
  return 0;
}
