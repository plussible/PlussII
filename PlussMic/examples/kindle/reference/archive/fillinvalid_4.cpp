#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(), 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Stream(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  try {
    std::cout << data.fillinvalid(pluss::mic::FillValue("n/a")) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
