#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.5, 2.5}))},
      {"b", Slot(pluss::make_series({1.0, 2.0}))},
  });
  data.save_streams("registry_streams");
  std::cout << Registry::load_streams("registry_streams").dtypes() << "\n";
  return 0;
}
