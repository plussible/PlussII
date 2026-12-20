#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_unkeyed << " " << audit.left_orphans << "\n";
  return 0;
}
