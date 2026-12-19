#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0}))},
  });
  try {
    data.put_("height", Stream(pluss::make_series({true, false})), 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "put_: " << e.message() << "\n";
  }
  return 0;
}
