#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({3.0}))}}),
  },
      Stream(pluss::make_note({"a", "b", "a"})));
  std::cout << data.label().pos("a") << "\n";
  return 0;
}
