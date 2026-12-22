#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = Shelf(pluss::make_series({5.0, 3.0, 3.0, 2.0}))
                    .label().set(Shelf(pluss::make_note({"minutes", "branch", "runner", "status"})))
                    .name("ndistinct");

  auto out = counts.framerize("unique_values");
  std::cout << out << "\n";
  return 0;
}
