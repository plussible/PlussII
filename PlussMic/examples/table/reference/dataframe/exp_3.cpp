#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({0.0, 1.0, 2.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.exp();
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
