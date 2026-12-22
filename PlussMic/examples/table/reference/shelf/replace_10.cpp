#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.replace("1", "one");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    auto bad2 = numbers.replace("1", "one", TextOptions{});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad3 = notes.replace(1.0, 2.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
