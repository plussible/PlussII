#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Slot(pluss::make_series({1.0, 1.0, 2.0}))},
      {"x", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto scores = Registry({
      {"a", Slot(pluss::make_series({1.0, 3.0}))},
      {"b", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({5.0, 6.0}))},
  });
  const std::vector<std::string_view> on = {"a", "b"};
  std::cout << people.unify(on, scores, on) << "\n";
  return 0;
}
