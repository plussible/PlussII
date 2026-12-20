#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"t", Stream(pluss::make_note({"a b", "a b"}))},
      {"id", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tfidf("t") << "\n";
  return 0;
}
