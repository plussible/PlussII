#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))}}).labels().set(pluss::make_note({"a", "b", "c"}));
  const auto other = Registry({{"x", Slot(pluss::make_series({10.0, 20.0}))}}).labels().set(pluss::make_note({"c", "a"}));
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.add(other, policy) << "\n";
  return 0;
}
