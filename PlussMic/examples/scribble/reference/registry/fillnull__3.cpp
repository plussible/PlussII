#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}});
  data.fillnull_("none");
  std::cout << data << "\n";
  return 0;
}
