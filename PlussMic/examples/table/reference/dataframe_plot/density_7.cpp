#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().density("midterm");
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
