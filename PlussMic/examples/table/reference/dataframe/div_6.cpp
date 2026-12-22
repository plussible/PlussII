#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.div(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
