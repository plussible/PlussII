#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings2 = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"NYC", "Boston", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped2 = readings2.labels().set({"region", "city"}, true, "/");

  auto out2 = grouped2.labels().depth();
  std::cout << out2; std::cout << "\n";
  return 0;
}
