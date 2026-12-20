#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"score", Stream(pluss::make_series({20.0, 30.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.how = pluss::relational::JoinHow::Cross;
  std::cout << people.join(scores, spec) << "\n";
  return 0;
}
