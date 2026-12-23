#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"aXbxc", "dXe"}));
  std::cout << data.nt().split("x", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
