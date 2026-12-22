#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"t", Slot(pluss::make_note({"a b", "a b"}))},
      {"id", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tfidf("t") << "\n";
  return 0;
}
