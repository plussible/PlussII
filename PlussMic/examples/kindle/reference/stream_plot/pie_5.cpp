#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, -1.0, 2.0, 0.0}));
  data.plot().pie().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
