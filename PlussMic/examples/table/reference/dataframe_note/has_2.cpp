#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto logs = DataFrame({
      {"logs", Shelf(pluss::make_note(
          {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = logs.nt().has("error");
  std::cout << out2; std::cout << "\n";

  auto out3 = logs.nt().has("error", {.case_sensitive = false});
  std::cout << out3; std::cout << "\n";
  return 0;
}
