#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 1.0, 2.0}))},
      {"city", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.validate = pluss::relational::RelationshipCardinality::OneToOne;
  try {
    std::cout << people.join(scores, spec) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
