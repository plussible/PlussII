#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto emails = Shelf(pluss::make_note({"alice@example", "bob@test", "invalid"}));
  auto out3 = emails.nt().replace(R"((\w+)@(\w+))", "$2#$1", {.regex = true});
  std::cout << out3; std::cout << "\n";
  return 0;
}
