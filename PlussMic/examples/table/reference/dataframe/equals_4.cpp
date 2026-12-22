#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto official = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  DataFrame bad;
  try {
    auto out = bad.equals(official.copy());
  } catch (const pluss::Error& e) {
    std::cout << "equals: " << e.message() << "\n";
  }
  return 0;
}
