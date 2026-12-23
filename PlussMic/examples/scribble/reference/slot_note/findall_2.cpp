#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"aBc", "Dd1"}));
  std::cout << data.nt().findall("[a-c]", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
