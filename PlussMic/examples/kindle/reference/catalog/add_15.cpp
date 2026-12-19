#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"x", Stream(pluss::make_series({1.0, 2.0, 3.0})).with_label(pluss::make_note({"a", "b", "c"}))}});
  const auto other = Catalog({{"x", Stream(pluss::make_series({10.0, 20.0})).with_label(pluss::make_note({"c", "a"}))}});
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.add(other, policy) << "\n";
  return 0;
}
