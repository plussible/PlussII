#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto out = shelf.align(pluss::make_note({"a", "b", "c"}), AlignOptions{.align = AlignBy::Both});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
