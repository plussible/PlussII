#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T09:47:12Z",
            "2024-06-01T14:05:00Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().floor("H");
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
