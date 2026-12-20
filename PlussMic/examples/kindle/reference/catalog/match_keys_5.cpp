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
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    const auto matched = none.match_keys(none, {"id"}, {"id"}, pluss::relational::JoinHow::Inner);
    std::cout << matched.pairs.left.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match_keys: " << e.message() << "\n";
  }
  return 0;
}
