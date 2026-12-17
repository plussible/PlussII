#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    data.plot().line().save_pdf("line.pdf");
  std::cout << "saved line.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
