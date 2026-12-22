#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"code", Slot(pluss::make_note({"--a--", "-b-"}))}}),
  });
  std::cout << data.nt().rstrip("-").registry(0) << "\n";
  return 0;
}
