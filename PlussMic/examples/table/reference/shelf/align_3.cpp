#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto feature_shelf = Shelf(pluss::make_series({1.5, 2.5}))
                            .label().set(pluss::make_note({"A2", "A1"}));

  auto out = feature_shelf.align(
      pluss::make_note({"A1", "A2"}),
      AlignOptions{.align = AlignBy::Feature}
  );
  std::cout << out; std::cout << "\n";
  return 0;
}
