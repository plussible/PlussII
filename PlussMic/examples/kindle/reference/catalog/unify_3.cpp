#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Stream(pluss::make_series({1.0, 1.0, 2.0}))},
      {"x", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto scores = Catalog({
      {"a", Stream(pluss::make_series({1.0, 3.0}))},
      {"b", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({5.0, 6.0}))},
  });
  const std::vector<std::string_view> on = {"a", "b"};
  std::cout << people.unify(on, scores, on) << "\n";
  return 0;
}
