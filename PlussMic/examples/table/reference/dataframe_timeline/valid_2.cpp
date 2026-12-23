#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-10T08:00:00Z",
            "",
            "2024-03-05T17:30:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().valid();
  } catch (const pluss::Error& e) {
    std::cout << "valid: " << e.message() << "\n";
  }
  return 0;
}
