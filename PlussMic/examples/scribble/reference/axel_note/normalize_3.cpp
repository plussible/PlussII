#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"\ufb01x"}))}}),
  });
  std::cout << data.nt().normalize(pluss::table::UnicodeForm::NFKC).registry(0) << "\n";
  return 0;
}
