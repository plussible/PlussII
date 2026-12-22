#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.rmul(10.0);
  } catch (const pluss::Error& e) {
    std::cout << "rmul: " << e.message() << "\n";
  }
  return 0;
}
