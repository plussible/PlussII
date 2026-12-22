#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labeled = Shelf(pluss::make_series({10.0, 20.0, 30.0}))
                     .label().set(pluss::make_note({"b", "a", "c"}));
  Shelf bad;
  try {
    auto out = bad.align(
        pluss::make_note({"x", "y", "z"}),
        AlignOptions{.align = AlignBy::Pos}
    );
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
