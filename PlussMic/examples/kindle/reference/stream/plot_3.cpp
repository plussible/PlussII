#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::DataFramePlotOptions options;
  data.plot(options).bar().save_pdf("bar.pdf");
  std::cout << "saved bar.pdf\n";
  return 0;
}
