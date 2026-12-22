#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
  try {
    const auto matched = none.match_keys(none, {"id"}, {"id"}, pluss::relational::JoinHow::Inner);
    std::cout << matched.pairs.left.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match_keys: " << e.message() << "\n";
  }
  return 0;
}
