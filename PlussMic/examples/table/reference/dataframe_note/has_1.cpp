#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto logs = DataFrame({
      {"logs", Shelf(pluss::make_note(
          {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << logs; std::cout << "\n";

  auto out1 = logs.nt().has("ERROR");
  std::cout << out1; std::cout << "\n";
  return 0;
}
