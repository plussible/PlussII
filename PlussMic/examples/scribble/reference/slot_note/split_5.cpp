#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"aXbxc", "dXe"}));
  std::cout << data.nt().split("x", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
