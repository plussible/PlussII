#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  auto numbers = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto out = notes.matmul(numbers);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
