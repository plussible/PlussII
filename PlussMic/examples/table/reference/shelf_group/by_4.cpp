#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto short_key = Shelf(pluss::make_note({"a", "b"}));

  try {
    auto out = sales.group().by(short_key).count();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
