#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().density("a").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
