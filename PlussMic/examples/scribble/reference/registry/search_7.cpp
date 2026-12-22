#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  try {
    std::cout << data.search().labels("zz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
