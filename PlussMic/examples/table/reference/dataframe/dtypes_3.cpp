#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
      {"raw_name",   pluss::make_note({"Ada", "Bola", "Chen"})},
  });
  DataFrame bad;
  try {
    auto out = bad.dtypes();
  } catch (const pluss::Error& e) {
    std::cout << "dtypes: " << e.message() << "\n";
  }
  return 0;
}
