#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  data.plot().hist(4).save_pdf("hist.pdf");
  std::cout << "saved hist.pdf\n";
  return 0;
}
