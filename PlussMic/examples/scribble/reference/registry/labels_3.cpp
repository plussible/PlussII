#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"name", Slot(pluss::make_note({"a", "b"}))}, {"v", Slot(pluss::make_series({1.0, 2.0}))}});
  const auto data = flat.labels().set("name");
  std::cout << data << "\n" << data.labels().values() << "\n";
  return 0;
}
