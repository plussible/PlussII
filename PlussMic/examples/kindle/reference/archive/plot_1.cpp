#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto figure = data.plot().depth("score");
  figure.save_pdf("depth.pdf");
  std::cout << "saved depth.pdf\n";
  return 0;
}
