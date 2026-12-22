#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labeled = Shelf(pluss::make_series({10.0, 20.0, 30.0}))
                     .label().set(pluss::make_note({"b", "a", "c"}));

  auto out = labeled.align(
      pluss::make_note({"a", "b", "d"}),
      AlignOptions{.align = AlignBy::Caselbl, .fill = 0.0}
  );
  std::cout << out; std::cout << "\n";
  return 0;
}
