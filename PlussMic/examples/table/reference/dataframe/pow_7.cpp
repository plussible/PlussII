#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.pow(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "pow: " << e.message() << "\n";
  }
  return 0;
}
