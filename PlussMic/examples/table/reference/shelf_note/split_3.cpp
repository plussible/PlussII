#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rows = Shelf(pluss::make_note({"a, b,c", "x , y", "single"}));
  auto out3 = rows.nt().split(R"(\s*,\s*)", {.regex = true, .prefix = "field"});
  std::cout << out3; std::cout << "\n";
  return 0;
}
