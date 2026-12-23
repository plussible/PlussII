#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto logs = DataFrame({
      {"logs", Shelf(pluss::make_note(
          {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out5 = logs.nt().has(R"(err\w*)", {.regex = true, .case_sensitive = false});
  std::cout << out5; std::cout << "\n";
  return 0;
}
