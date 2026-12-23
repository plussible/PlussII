#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto words = Shelf(pluss::make_note({"p", "q", "r"}));
  auto key = Shelf(pluss::make_note({"a", "a", "b"}));

  try {
    auto out = words.group().by(key).agg({ShelfGroupSpec{"total", GroupOp::Sum}});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
