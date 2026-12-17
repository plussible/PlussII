#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-1.0, 0.0}));
  try {
    data.plot().pie().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "pie: " << e.message() << "\n";
  }
  return 0;
}
