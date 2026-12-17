#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  data.plot().line().save_pdf("line.pdf");
  std::cout << "saved line.pdf\n";
  return 0;
}
