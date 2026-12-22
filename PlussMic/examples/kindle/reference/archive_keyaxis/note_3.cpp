#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"x"}))}, {"b", Stream(pluss::make_note({"y"}))}, {"c", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().note() << "\n";
  return 0;
}
