#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::DataFrame::GroupOptions options;
  const auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  std::cout << data.group(options, policy).by("city").mean("sales") << "\n";
  return 0;
}
