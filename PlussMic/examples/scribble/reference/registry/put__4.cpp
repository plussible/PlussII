#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0}))},
  });
  try {
    data.put_("height", Slot(pluss::make_series({true, false})), 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "put_: " << e.message() << "\n";
  }
  return 0;
}
